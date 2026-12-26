# RollerCAN I2C: PID configuration from Home Assistant

This transport is independently loadable with `m5stack_roller`. The two transports
share identical common sources; load the common platform once in a combined configuration.

## Optional entities

```yaml
number:
  - platform: m5stack_roller
    m5stack_roller_id: motor
    speed_kp: {name: Speed Kp}
    speed_ki: {name: Speed Ki}
    speed_kd: {name: Speed Kd}
    position_kp: {name: Position Kp}
    position_ki: {name: Position Ki}
    position_kd: {name: Position Kd}
button:
  - platform: m5stack_roller
    m5stack_roller_id: motor
    restore_default_speed_pid: {name: Restore Default Speed PID}
    save_to_flash: {name: Save Parameters}
text_sensor:
  - platform: m5stack_roller
    m5stack_roller_id: motor
    pid_write_result: {name: PID Write Result}
```

Bind `motor` to the `m5stack_roller_can_i2c` component. Polling reads the actual PID registers,
not assumed defaults. All six PID numbers and both configuration buttons default to
`entity_category: config`. No gains are written during boot. A gain change writes only
four bytes, then verifies all twelve bytes of the active group. A full restore writes
only the speed group; position tuning is deliberately preserved.

## V1 baseline speed PID

| Model | Kp | Ki | Kd | Raw P / I / D |
|---|---:|---:|---:|---|
| Roller485 | 15 | 0.0001 | 400 | 1500000 / 1000 / 40000000 |
| RollerCAN | 15 | 0.01 | 400 | 1500000 / 100000 / 40000000 |

Source: M5Stack `M5Unit-Roller485-Internal-FW`, commit `30898bd531b47197960f01e505270756a2461eac`,
`code/ROLLER485/MyFile/src/mysys.c`; `M5Unit-RollerCAN-Internal-FW`, commit `3963b9f`,
`code/ROLLERCAN/MyFile/src/mysys.c`. Both V1 protocol handlers are in `Core/Src/main.c`.
These are baseline/light-load values, not automatic tuning or a promise of exact speed
under every load or firmware version. Roller485 previously reached about 7.84 rpm at a
10 rpm request during a five-second test; speed accuracy still needs tuning.

Both buttons act only on their parent motor. Restore works with nonzero tuning too;
it is not restricted to all-zero PID. Output, status and error must all be zero, and
all prerequisite reads must succeed. Neither button starts or stops the motor.
Writes/readbacks can differ when the motor uses a preset rather than User-Def. The
result sensor reports this explicitly; the driver never changes the motor menu or
claims that an ACK means the active PID changed. Select User-Def manually if required.

## Persistence

Restore and gain changes write RAM only. Save is a separate explicit action to `0xF0`.
V1 saves a bundle including both PID groups, communication settings, RGB and protection
settings, not PID alone. There is no automatic save and no automatic retry. The driver
requires successful idle/PID reads, nonzero speed PID, no unresolved write mismatch,
and a ten-second interval between save attempts. A successful ACK is reported as
`Flash request sent; verify after power cycle`, not proof of nonvolatile persistence.
The previous firmware's baseline restore was tested on hardware; the new native buttons
and Flash persistence still require post-flash hardware acceptance.

## Home Assistant layout

Entity categories put tuning in Configuration; they do not specify a device-page card
order. The project supplies a separate native `vertical-stack` dashboard card ordered
Controls, Configuration, Sensor Data. Flash confirmation is a dashboard action feature,
not a confirmation gate on direct service calls or the native device-page button.

## Verification

ESPHome 2026.12.1: independent transport configuration and full build, combined build,
and source-archive delivery build passed. ESP-IDF uses ESPHome's default (6.1.1 in this
local environment), without a YAML version override. Both model-specific real C++ headers
were tested with isolated simulated I2C maps: idle/error/read failures, model gains,
nonzero restore, no-op repeat, single-term writes, full-group verification, preset mismatch,
write failure, manual Flash command, cooldown and cross-device isolation.
