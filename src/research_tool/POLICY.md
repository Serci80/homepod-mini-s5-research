# Research Tool Policy (V1)

Allowed:

- USB host enumeration and descriptor reads
- VID/PID observation and state classification
- Timing marks and logging to serial / ring buffer
- Documentation of boot sequences

Forbidden in this tree:

- usbliter8 or any SecureROM exploit payload
- Active USB attacks / malformed transfers for exploitation
- Driving HomePod test pads / FORCE_DFU / SWD from this firmware
- Forcing DFU by any means

Later invasive work needs a **separate** freigabe and a separate code path — not this V1 platform.
