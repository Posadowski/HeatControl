# HeatControl Device API Client

> **Status:** Draft — describes the current HeatControl client implementation.
>
> This document records the device API contract currently expected by HeatControl.
> It does not describe the finalized AlcoControl firmware API contract.

## 1. Related firmware specification

The canonical specification for the firmware API is maintained in the AlcoControl repository:

- [AlcoControl HTTP API](https://github.com/Posadowski/AlcoControl/blob/master/docs/API.md)

The two repositories do not synchronize documentation files automatically. This document describes the client-side implementation in HeatControl; the AlcoControl document describes the API implemented by the firmware.

## 2. Current HTTP endpoint

The current `Esp32Client` implementation sends:

| Property | Value |
|---|---|
| Method | `GET` |
| Path | `/api/status` |
| Default base URL | `http://192.168.1.100` |
| Default request timeout | 5000 ms |
| Response format | JSON object |

The base URL can be supplied to the `Esp32Client` constructor. The request timeout can also be supplied to the constructor. A timeout value less than or equal to zero is replaced with the default value of 5000 ms.

The client does not currently retry failed requests.

## 3. Expected JSON response

The response must be a JSON object containing all four fields below.

Example:

```json
{
  "temperature": 25.5,
  "target_temperature": 30.0,
  "heater_enabled": true,
  "sensor_ok": true
}
```

| Field | Required JSON type | Meaning in HeatControl |
|---|---|---|
| `temperature` | number | Current temperature in °C |
| `target_temperature` | number | Target temperature in °C |
| `heater_enabled` | boolean | Heater state reported by the device |
| `sensor_ok` | boolean | Sensor validity state reported by the device |

Both temperature values must be finite numbers. The client rejects non-finite values.

The client does not currently enforce a physical temperature range.

All four fields are required. If a field is missing or has the wrong type, the response is rejected and `communicationError` is emitted.

Additional JSON fields are ignored by the current client.

## 4. Internal status representation

After successful parsing and validation, the client stores the values in `DeviceStatus` and emits `statusReceived`.

The current structure is:

```cpp
struct DeviceStatus {
    double temperature = 0.0;
    double target_temperature = 0.0;
    bool heater_enabled = false;
    bool sensor_ok = false;
};
```

`DeviceStatus` is an internal C++ data structure. It is not itself a JSON schema.

## 5. Client interface

`IDeviceClient` defines the common interface used by the application:

- `requestStatus()` — requests the latest device status.
- `statusReceived(DeviceStatus status)` — emitted when a valid status is received.
- `communicationError(const QString &message)` — emitted when a communication or response-processing error occurs.

`Esp32Client` implements this interface using Qt Network.

## 6. Request lifecycle and error handling

Only one status request may be pending at a time. If `requestStatus()` is called while a request is already pending, the additional call is ignored.

The request timeout is implemented using a single-shot `QTimer`. When the timer expires, the network reply is aborted and the client emits the translated error message:

- `Request timed out`

Other error cases handled by the client include:

- network or HTTP reply errors — emits the reply's error string;
- invalid JSON — emits a JSON parser error;
- a JSON response that is not an object — emits `JSON response is not an object`;
- missing fields, incorrect JSON types, or non-finite temperature values — emits `Invalid or missing fields in JSON response`.

A valid response updates the stored `DeviceStatus` and emits `statusReceived`. Invalid responses do not replace the previously stored status.

The client does not currently expose HTTP status codes through its public interface. It logs the status code when a reply error occurs.

## 7. Current compatibility limitation

The current HeatControl client expects:

- `GET /api/status`;
- `temperature`;
- `target_temperature`;
- `heater_enabled`;
- `sensor_ok`.

The currently documented AlcoControl firmware API instead provides:

- `GET /api/heater/status`, with `running`, `temperature`, `target`, `power`, and `fault`;
- `GET /api/sensors`, with sensor identifiers, readings, and uptime timestamps.

There is currently no `/api/status` endpoint in the documented AlcoControl implementation. The firmware response also does not provide direct equivalents for all fields expected by HeatControl.

Therefore, the current HeatControl `Esp32Client` is **not yet compatible** with the current AlcoControl firmware API.

Do not treat the current client schema as an approved future firmware contract. The endpoint and field mapping must be agreed between the two projects before changing either implementation.

## 8. Change policy

- This document describes the client implementation in the HeatControl repository.
- The AlcoControl repository's `docs/API.md` remains the canonical specification of the firmware API.
- Changes to the HeatControl client's endpoint, request behavior, response fields, validation, or error handling must be reflected here in the same change.
- Changes to the firmware API must be documented in AlcoControl's canonical API specification.
- The two documents should be reviewed together whenever a change affects compatibility.
- Do not silently reinterpret fields or assume that similarly named fields have identical semantics.
