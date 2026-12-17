# Part 2 — LPC1768 setup

Use the faculty-supplied `txCmdFRTOS` archive and `README_LabSTR.txt` as the reference. The application uses Mbed CLI 1, the LPC1768 target, GCC_ARM 6.3.1 (2017 Q2), and the original FreeRTOS kernel and legacy build tools. Do not upgrade or replace these dependencies.

## SDK provisioning

The original Mbed SDK directory is local, not a Git submodule. Extract the teacher's `txCmdFRTOS` ZIP outside this repository. From `part2/monitoring_alarm`, copy the extracted `txCmdFRTOS/mbed/` directory here if it is missing. Do not overwrite an existing working SDK without checking its revision. Remove only the copied SDK's nested `.git` metadata if necessary. Keep `mbed.bld` at the supplied revision `b2409a7ad3b2b424f275bb61fbba2b3442493a80`. The teacher's FreeRTOS kernel is provided in `libs/freertos-cm3/`, and the hardware drivers are in `libs/drivers/`. The legacy build tools remain in `.temp/tools/`; if they are missing, restore them from the teacher's archive. Keep the local SDK in the root `mbed/` directory and its `mbed.bld` reference at the project root for Mbed Classic CLI discovery. Do not copy additional copies of FreeRTOS or drivers into the application root. After changing branches, check that only the relocated library directories exist; move any untracked files from the old directories outside the application before compiling. Do not copy the example application's `main.cpp` or `BUILD/` directory over this application.

From the application directory, activate the local development environment and run:

```sh
mbed compile -c -m LPC1768 -t GCC_ARM
```

Once compilation succeeds, connect and mount the board, then run `mbed compile --flash` and reset the board. The serial console is 115200 baud. See the supplied lab README for compiler configuration.

## Current integration limits

The original console still contains the teacher's example commands. The temperature task is initialized with a shared I2C mutex and no sound queue because the sound task is not implemented. The RTC service initializes its mutex and hardware alarm interrupt at startup, and temperature timestamps use its synchronized clock access. Both alarm producers currently have no sound queue; the future sound task must provide the same queue (items of type `AlarmEvt`) to both initialization functions. The RTC alarm remains disabled at startup and the example console does not expose RTC commands. The sound task and remaining project functionality are not yet integrated. Successful compilation does not validate these features.
