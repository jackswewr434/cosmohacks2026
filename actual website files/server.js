//getting the temperature data and other things.... 
let wsurl = null;
async function getData(endpoint){
    const tempElement = document.getElementById("temp");
    const humidElement = document.getElementById("humidity");
    const dbElement = document.getElementById("decibals");
    const gasElement = document.getElementById("gas");
    try{
        const response = await fetch("/api/data", {cache: "no-store"});
        if(!response.ok) throw new Error(`Server returned ${response.status}`);

        const data = await response.json();
        const temperature = parseFloat(data.temp);
        const humidity = parseFloat(data.humidity);
        const decibals = parseFloat(data.decibals);
        const gas = parseFloat(data.gas);
        if(data.ip) wsurl = data.ip;
        tempElement.textContent = Number.isNaN(temperature) ? "waiting for sensor..." : `${temperature.toFixed(1)} F`;
        humidElement.textContent = Number.isNaN(humidity) ? "waiting for sensor..." : `${humidity.toFixed(1)} %`;
        dbElement.textContent = Number.isNaN(decibals) ? "waiting for microphone..." : `${decibals.toFixed(1)} dB`;
        gasElement.textContent = Number.isNaN(gas) ? "waiting for sensor..." : `ecO2 = ${gas.toFixed(1)} ppm`;
        updateGauge(gas);
    }
        catch (err){
            tempElement.textContent = "cant read data";
            humidElement.textContent = "cant read data";
            dbElement.textContent = "cant read data";
            gasElement.textContent = "cant read data";
            updateGauge(NaN);
            console.error("Could not load data:", err);
        }
}

//moves the co2 gauge, scale goes from 400 to 2000 ppm
function updateGauge(ppm){
    const needle = document.getElementById("gasNeedle");
    const status = document.getElementById("gasStatus");
    const hasData = !Number.isNaN(ppm);
    const percent = hasData ? Math.min(1, Math.max(0, (ppm - 400) / 1600)) : 0;
    needle.style.transform = `rotate(${percent * 180 - 90}deg)`;
    if(!hasData) status.textContent = "";
    else if(ppm < 800) status.textContent = "Good air";
    else if(ppm < 1200) status.textContent = "Getting stuffy";
    else status.textContent = "Open a window";
}

getData("/");
setInterval(getData, 2500);

//need to get this dynamically
const canvas = document.getElementById("wave");
const ctx = canvas.getContext("2d");

const history = new Uint8Array(175);
let writeIdx = 0;
let currentRms = 0;
let phase = 0;


function connectWaveSocket(){
    if(!wsurl){
        setTimeout(connectWaveSocket, 500);
        return;
    }
    const ws = new WebSocket("ws://" + wsurl + ":81");
    ws.binaryType = "arraybuffer";
    
    ws.onmessage = (event)=>{
        const bytes = new Uint8Array(event.data);
        for (let i = 0; i + 1 <bytes.length; i += 2){
            currentRms = bytes[i] / 255;
            history[writeIdx] = bytes[i + 1];
            writeIdx = (writeIdx + 1) % history.length;
        }
    };

    ws.onclose = () =>{
        setTimeout(connectWaveSocket, 2000);
    };
}

function drawWave(){
    requestAnimationFrame(drawWave);
    ctx.fillStyle = "#1f0b31";
    ctx.fillRect(0, 0, canvas.clientWidth, canvas.height);
    const barW = canvas.width / history.length;
    const midY = canvas.height / 2;
    ctx.fillStyle = "#460083";


    for (let i = 0; i < history.length; i++) {
        const idx = (writeIdx + i) % history.length;
        const h = Math.max(2, (history[idx] / 255) * (canvas.height * 0.9));
        ctx.fillRect(i * barW, midY - h / 2, Math.max(1, barW - 1), h);
    }

    phase += 0.25;
    ctx.strokeStyle = "rgba(248, 250, 252, 0.5)";
    ctx.lineWidth = 1.5;
    ctx.beginPath();
    for (let x = 0; x < canvas.width; x += 4) {
        const env = Math.sin((x / canvas.width) * Math.PI);
        const y = midY + Math.sin(x * 0.05 + phase) * currentRms * midY * env;
        if (x === 0) ctx.moveTo(x, y);
        else ctx.lineTo(x, y);
    }
    ctx.stroke();
}

connectWaveSocket();
drawWave();