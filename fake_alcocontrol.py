
import json
import math
import threading
import time

from http.server import BaseHTTPRequestHandler, ThreadingHTTPServer
from urllib.parse import urlparse, parse_qs


HOST = "127.0.0.1"
PORT = 8080

MIN_TARGET_TEMPERATURE = -20.0
MAX_TARGET_TEMPERATURE = 105.0

START_TIME = time.monotonic()

state = {
    "scenario": "normal",
    "heater_enabled": True,
    "target_temperature": 65.0
}

state_lock = threading.Lock()


HTML_PAGE = """
<!DOCTYPE html>
<html lang="en">
<head>
<meta charset="UTF-8">
<meta name="viewport" content="width=device-width, initial-scale=1">
<title>Fake AlcoControl</title>
<style>
body {
    font-family: Arial, sans-serif;
    background: #17191f;
    color: #eee;
    max-width: 700px;
    margin: 30px auto;
    padding: 15px;
}
h1, h2 { color: #8ab4f8; }
button {
    padding: 12px 18px;
    margin: 5px;
    border: 0;
    border-radius: 6px;
    cursor: pointer;
    background: #343a46;
    color: white;
}
button:hover { background: #4b5565; }
input {
    padding: 10px;
    width: 100px;
}
.panel {
    background: #252a34;
    padding: 18px;
    margin: 15px 0;
    border-radius: 8px;
}
#result { white-space: pre-wrap; }
</style>
</head>
<body>

<h1>Fake AlcoControl</h1>
<p>HeatControl API v1 simulator</p>

<div class="panel">
<h2>Scenarios</h2>

<button onclick="scenario('normal')">Normal operation</button>
<button onclick="scenario('invalid')">Invalid reading</button>
<button onclick="scenario('stale')">Sensor timeout</button>
<button onclick="scenario('overtemp')">Overtemperature</button>
<button onclick="scenario('communication')">Communication error</button>
<button onclick="scenario('one_sensor')">One sensor</button>
<button onclick="scenario('three_sensors')">Three sensors</button>
</div>

<div class="panel">
<h2>Heater control</h2>
<button onclick="control({heater_enabled:true})">Heater ON</button>
<button onclick="control({heater_enabled:false})">Heater OFF</button>
</div>

<div class="panel">
<h2>Target temperature</h2>
<input id="target" type="number" value="65" min="-20" max="105" step="0.5">
<button onclick="setTarget()">Apply</button>
</div>

<div class="panel">
<h2>Current simulator state</h2>
<div id="result">Loading...</div>
<button onclick="refresh()">Refresh</button>
</div>

<script>
async function scenario(name) {
    await fetch('/__fake/scenario?name=' + name);
    refresh();
}

async function control(data) {
    await fetch('/__fake/control', {
        method: 'POST',
        headers: {'Content-Type': 'application/json'},
        body: JSON.stringify(data)
    });
    refresh();
}

async function setTarget() {
    const value = Number(document.getElementById('target').value);

    if (!Number.isFinite(value) || value < -20 || value > 105) {
        alert('Target must be between -20 and 105.');
        return;
    }

    await control({target_temperature: value});
}

async function refresh() {
    const response = await fetch('/__fake/state');
    const data = await response.json();

    document.getElementById('result').textContent =
        'Scenario: ' + data.scenario + '\\n' +
        'Heater: ' + (data.heater_enabled ? 'ON' : 'OFF') + '\\n' +
        'Target temperature: ' + data.target_temperature + ' °C';
}

refresh();
setInterval(refresh, 3000);
</script>

</body>
</html>
"""


def heater_can_run(scenario):
    return scenario not in {
        "invalid",
        "stale",
        "overtemp"
    }


def create_status():
    with state_lock:
        scenario = state["scenario"]
        heater_enabled = state["heater_enabled"]
        target = state["target_temperature"]

    elapsed = time.monotonic() - START_TIME

    temperature = round(
        24.5 + math.sin(elapsed / 10.0) * 2.0,
        2
    )

    heater_fault = "none"
    sensor_ok = True
    primary_value = temperature
    primary_age = 150

    sensors = [
        {
            "id": "sensor_1",
            "value": primary_value,
            "age_ms": primary_age
        },
        {
            "id": "sensor_2",
            "value": 23.8,
            "age_ms": 350
        }
    ]

    if scenario == "invalid":
        sensor_ok = False
        heater_fault = "invalid_reading"
        heater_enabled = False
        sensors[0]["value"] = None

    elif scenario == "stale":
        sensor_ok = False
        heater_fault = "sensor_timeout"
        heater_enabled = False
        sensors[0]["age_ms"] = 6001
        sensors[1]["age_ms"] = 6200

    elif scenario == "overtemp":
        temperature = 106.0
        heater_enabled = False
        heater_fault = "overtemperature"
        sensors[0]["value"] = 106.0

    elif scenario == "one_sensor":
        sensors = [sensors[0]]

    elif scenario == "three_sensors":
        sensors.append({
            "id": "sensor_3",
            "value": 26.1,
            "age_ms": 500
        })

    heater_power = 35.0 if heater_enabled else 0.0

    return {
        "api_version": 1,
        "temperature": temperature,
        "target_temperature": target,
        "heater_enabled": heater_enabled,
        "sensor_ok": sensor_ok,
        "heater_power": heater_power,
        "heater_fault": heater_fault,
        "primary_sensor_id": "sensor_1",
        "sensors": sensors
    }


class FakeAlcoControlHandler(BaseHTTPRequestHandler):

    def send_json(self, data, status=200):
        response = json.dumps(data).encode("utf-8")

        self.send_response(status)
        self.send_header("Content-Type", "application/json")
        self.send_header("Content-Length", str(len(response)))
        self.end_headers()

        self.wfile.write(response)

    def read_body(self):
        length = int(self.headers.get("Content-Length", 0))

        if length < 0:
            raise ValueError("Invalid content length")

        return self.rfile.read(length)

    def do_GET(self):
        parsed = urlparse(self.path)

        if parsed.path == "/":
            response = HTML_PAGE.encode("utf-8")

            self.send_response(200)
            self.send_header("Content-Type", "text/html; charset=utf-8")
            self.send_header("Content-Length", str(len(response)))
            self.end_headers()
            self.wfile.write(response)
            return

        if parsed.path == "/api/status":
            with state_lock:
                scenario = state["scenario"]

            if scenario == "communication":
                self.send_json(
                    {"error": "Simulated communication error"},
                    503
                )
                return

            self.send_json(create_status())
            return

        if parsed.path == "/__fake/scenario":
            params = parse_qs(parsed.query)
            name = params.get("name", ["normal"])[0]

            allowed = {
                "normal",
                "invalid",
                "stale",
                "overtemp",
                "communication",
                "one_sensor",
                "three_sensors"
            }

            if name not in allowed:
                self.send_json({"error": "Unknown scenario"}, 400)
                return

            with state_lock:
                state["scenario"] = name

                if not heater_can_run(name):
                    state["heater_enabled"] = False

            self.send_json({
                "success": True,
                "scenario": name
            })
            return

        if parsed.path == "/__fake/state":
            with state_lock:
                current = dict(state)

            self.send_json(current)
            return

        self.send_error(404)

    def do_POST(self):
        parsed = urlparse(self.path)

        if parsed.path == "/api/heater/start":
            with state_lock:
                if heater_can_run(state["scenario"]):
                    state["heater_enabled"] = True

                running = state["heater_enabled"]

            self.send_json({"running": running})
            return

        if parsed.path == "/api/heater/stop":
            with state_lock:
                state["heater_enabled"] = False

            self.send_json({"running": False})
            return

        if parsed.path == "/api/heater/target":
            try:
                body = self.read_body().decode("utf-8")
                params = parse_qs(body)

                values = params.get("value", [])

                if len(values) != 1:
                    raise ValueError("Missing or duplicate value")

                target = float(values[0])

                if (
                    not math.isfinite(target)
                    or target < MIN_TARGET_TEMPERATURE
                    or target > MAX_TARGET_TEMPERATURE
                ):
                    self.send_json(
                        {"error": "Target temperature out of range"},
                        400
                    )
                    return

                with state_lock:
                    state["target_temperature"] = target

                self.send_json({"target": target})

            except (ValueError, UnicodeDecodeError):
                self.send_json(
                    {"error": "Invalid target temperature"},
                    400
                )

            return

        if parsed.path == "/__fake/control":
            try:
                data = json.loads(self.read_body())

                if not isinstance(data, dict):
                    raise ValueError("Control data must be an object")

                with state_lock:
                    if "heater_enabled" in data:
                        enabled = data["heater_enabled"]

                        if not isinstance(enabled, bool):
                            raise ValueError(
                                "heater_enabled must be boolean"
                            )

                        if enabled and not heater_can_run(state["scenario"]):
                            raise ValueError(
                                "Cannot start heater in current scenario"
                            )

                        state["heater_enabled"] = enabled

                    if "target_temperature" in data:
                        target = data["target_temperature"]

                        if (
                            isinstance(target, bool)
                            or not isinstance(target, (int, float))
                            or not math.isfinite(target)
                            or target < MIN_TARGET_TEMPERATURE
                            or target > MAX_TARGET_TEMPERATURE
                        ):
                            raise ValueError(
                                "Invalid target temperature"
                            )

                        state["target_temperature"] = float(target)

                self.send_json({"success": True})

            except (ValueError, TypeError, json.JSONDecodeError):
                self.send_json(
                    {"error": "Invalid control data"},
                    400
                )

            return

        self.send_error(404)

    def log_message(self, format, *args):
        print("[Fake AlcoControl]", format % args)


if __name__ == "__main__":
    server = ThreadingHTTPServer(
        (HOST, PORT),
        FakeAlcoControlHandler
    )

    print("Fake AlcoControl v2 is running.")
    print("Simulator: http://127.0.0.1:8080")
    print("API:       http://127.0.0.1:8080/api/status")
    print("Press Ctrl+C to stop.")

    try:
        server.serve_forever()
    except KeyboardInterrupt:
        print("\\nStopping Fake AlcoControl...")
        server.server_close()
