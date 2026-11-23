const char PAGE[] = R"rawliteral(
<!DOCTYPE html>
<html>
<head>
  <meta charset="utf-8">
  <meta name="viewport" content="width=device-width, initial-scale=1">
  <script src="https://cdn.jsdelivr.net/npm/chart.js"></script>
  <title>Monitor</title>
</head>
<body>
  <h1>Environmental monitor</h1>
  
  <p>Temperature: <span id="temp">--</span> °C</p>
  <p>Humidity: <span id="humidity">--</span> %</p>
  <p>Gas: <span id="gas">--</span> </p>
  <p>Status: <span id="alarm">--</span> </p>
 
  <canvas id="tempChart"></canvas>
  <canvas id="humidityChart"></canvas>
  <canvas id="gasChart"></canvas>
  
  <script>
    async function update() {
      
      const response = await fetch('/data');
      const data = await response.json();
      const time = new Date().toLocaleTimeString();
      const statusEl = document.getElementById('alarm');

      if(!data.sensorOK){
        statusEl.textContent = 'SENSOR ERROR';
        statusEl.style.color = 'orange';
      } else if (data.alarm){
        statusEl.textContent = 'DANGER';
        statusEl.style.color = 'red';
      } else {
        statusEl.textContent = 'OK';
        statusEl.style.color = 'green';
      }

      document.getElementById('temp').textContent = data.temperature;
      document.getElementById('humidity').textContent = data.humidity;
      document.getElementById('gas').textContent = data.gas;
      
      addPoint(tempChart, time, data.temperature);
      addPoint(humidityChart, time, data.humidity);
      addPoint(gasChart, time, data.gas);
    }

    function createChart(id, textLabel){
      return new Chart(document.getElementById(id), {
      type: 'line',
      data: {
        labels: [],
        datasets: [{ label: textLabel, data: [] }]
        }
      });
    }

    const tempChart = createChart('tempChart', 'Temperature (°C)');
    const humidityChart = createChart('humidityChart', 'Humidity %');
    const gasChart = createChart('gasChart', 'Gas');


    function addPoint(chart, label, value) {
      chart.data.labels.push(label);
      chart.data.datasets[0].data.push(value);
      if (chart.data.labels.length > 30) {
        chart.data.labels.shift();
        chart.data.datasets[0].data.shift();
      }
      chart.update();
    }



    update();
    
    setInterval(update, 2000);
  </script>

</body>
</html>
)rawliteral";