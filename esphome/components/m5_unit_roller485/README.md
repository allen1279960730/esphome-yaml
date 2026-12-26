# M5Stack Unit Roller485 over I2C

This component starts from `m5stack/esphome`, branch `m5-dev`, commit
`e373ddcfe19e00bdc3915162489988971fc1f1ae`. Its name remains
`m5_unit_roller485`. The original motor, stall protection, mode, targets,
reset-stall button, RGB LED and telemetry interfaces are retained.
The speed target schema remains -21000 to 21000 rpm; that is an input range,
not a guarantee of attainable speed under load.

## Optional PID entities

Configure these in their existing entity platforms, not in the hub:

```yaml
number:
  - platform: m5_unit_roller485
    speed_kp:
      name: Speed Kp
    speed_ki:
      name: Speed Ki
    speed_kd:
      name: Speed Kd
    position_kp:
      name: Position Kp
    position_ki:
      name: Position Ki
    position_kd:
      name: Position Kd
button:
  - platform: m5_unit_roller485
    restore_pid:
      name: Restore PID
text_sensor:
  - platform: m5_unit_roller485
    pid_result:
      name: PID Result
```

With multiple hubs, set `m5_unit_roller485_id` on each platform entry.
All eight new entities are optional. PID numbers and the restore button are
configuration entities; the result is diagnostic. No periodic PID reads are
added if no PID number is configured.

### Restore values

| Loop | Kp | Ki | Kd |
| --- | ---: | ---: | ---: |
| Speed | 15 | 0.0001 | 400 |
| Position | 15 | 0.000003 | 400 |

These are the Roller485 V1 light-load coefficients, not automatic tuning or a
promise of stable operation with every load. Source: M5Stack
`M5Unit-Roller485-Internal-FW`, commit
`30898bd531b47197960f01e505270756a2461eac`, `mysys.c` and `main.c`.
P/D use a scale of 100000; I uses 10000000. The UI shows coefficients, not raw
register integers. Number inputs are nonnegative; the configured maxima are
42949 for P/D and 429 for I. ESPHome uses float values, so precision at large
coefficients is lower than the advertised minimum step.

### Important device behavior

1. Select **User-Def for both speed and position PID in the Roller485 menu**.
   Firmware writes the custom bank but reads the active bank. This I2C protocol
   does not provide a command to select that menu preset. If another preset is
   active, a successful I2C ACK alone does not establish that the change is active.
2. Disable the motor and clear faults first. Each write checks real output,
   system-status and error registers, not a potentially stale HA switch.
   The component refuses PID changes while enabled/running/faulted; it does not
   stop or restart the motor on the user's behalf.
3. Editing a coefficient writes only its four bytes, then reads and compares
   the complete loop. HA receives actual readback, never a speculative requested
   value. A mismatch or bus failure is reported through logs and `pid_result`.
4. Restore writes and verifies the speed loop, then the position loop. These
   transfers are **not atomic**; an error can leave a partial restore. Check all
   six readbacks and retry after correcting the problem. There is no rollback.
5. Restore does not start the motor, run at boot, or send the Flash-save command.
   Values are not guaranteed to survive a Roller power cycle. Persistence and
   preset selection remain device-side operations.

## Dial v1.1 example

See `examples/roller485/dial-v1-1.yaml` and
`examples/roller485/ha-card.yaml` in this branch. The example uses PORT.A:
SDA GPIO13, SCL GPIO15, 100 kHz, I2C address 0x64. Set the Roller485 to I2C mode
and supply the voltage required by your Roller hardware. No supply-voltage
control is implemented by this component.

The example follows ESPHome's default ESP-IDF; it specifies no IDF version.
The public example needs `wifi_ssid`, `wifi_password`, and `roller_api_key` in
your local `secrets.yaml`. The API key must be a valid base64-encoded 32-byte key.
Do not commit that file.

The supplied HA card orders **Control -> PID parameters -> Sensor data**, with
the restore button first in the PID card. Replace example entity IDs if HA has
assigned different ones. A component cannot create arbitrary sections in HA's
built-in device details page; the supplied dashboard card provides this layout.
No HACS/custom card or permission for device-initiated HA actions is required.

## Verification and upstream work

Validated with ESPHome 2026.12.1 and its default ESP-IDF 6.1.1. Local host tests
use the real driver with mocked ESPHome interfaces and I2C: they are not a
hardware test or the complete upstream test runner. Configuration variants also
cover hub-only, restore-only, number-only, result-only and multiple hubs.
Hardware behavior and HA rendering must still be checked after flashing.

This configuration repository is a staging area. A later PR to
`m5stack/esphome:m5-dev` should be made from a branch based on that repository,
containing only the driver and test changes. Do not submit this configuration
repository's full history as the component PR.
