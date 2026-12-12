clean:
	rm build -rf

init-psu:
	cmake -S . -B build/psu -DBOARD=psu -DCMAKE_TOOLCHAIN_FILE=boards/psu/cmake/gcc-arm-none-eabi.cmake

init-vacuum:
	cmake -S . -B build/vacuum -DBOARD=vacuum -DCMAKE_TOOLCHAIN_FILE=boards/vacuum/cmake/gcc-arm-none-eabi.cmake

init-solenoid:
	cmake -S . -B build/solenoid -DBOARD=solenoid -DCMAKE_TOOLCHAIN_FILE=boards/solenoid/cmake/gcc-arm-none-eabi.cmake

init-mfc:
	cmake -S . -B build/mfc -DBOARD=mfc -DCMAKE_TOOLCHAIN_FILE=boards/mfc/cmake/gcc-arm-none-eabi.cmake

init-all: init-psu init-vacuum init-solenoid init-mfc

build-psu: init-psu
	cmake --build build/psu

build-vacuum: init-vacuum
	cmake --build build/vacuum

build-solenoid: init-solenoid
	cmake --build build/solenoid

build-mfc: init-mfc
	cmake --build build/mfc

build-all: init-all build-psu build-vacuum build-solenoid build-mfc

flash-psu: init-psu
	cmake --build build/psu --target flash

flash-vacuum: init-vacuum
	cmake --build build/vacuum --target flash

flash-solenoid: init-solenoid
	cmake --build build/solenoid --target flash

flash-mfc: init-mfc
	cmake --build build/mfc --target flash
