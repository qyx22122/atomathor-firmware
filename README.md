# Atomathor-firmware
## Command to setup cmake:
```
cmake -S . -B build/psu -DBOARD=psu -DCMAKE_TOOLCHAIN_FILE=boards/psu/cmake/gcc-arm-none-eabi.cmake
cmake -S . -B build/vacuum -DBOARD=vacuum -DCMAKE_TOOLCHAIN_FILE=boards/vacuum/cmake/gcc-arm-none-eabi.cmake
cmake -S . -B build/solenoid -DBOARD=solenoid -DCMAKE_TOOLCHAIN_FILE=boards/solenoid/cmake/gcc-arm-none-eabi.cmake
cmake -S . -B build/mfc -DBOARD=mfc -DCMAKE_TOOLCHAIN_FILE=boards/mfc/cmake/gcc-arm-none-eabi.cmake
```
## Command to build:
```
cmake --build build/psu
arm-none-eabi-objcopy -O binary   build/psu/atomathor_psu.elf   build/psu/atomathor_psu.bin
st-flash write build/psu/atomathor_psu.bin 0x08000000
```
