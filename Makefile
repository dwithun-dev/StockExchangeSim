.RECIPEPREFIX = >
.PHONY: all build clean run-firm run-exchange

all: build

build:
> cmake -S . -B build -G Ninja -DCMAKE_EXPORT_COMPILE_COMMANDS=ON
> cmake --build build

clean:
> rm -rf build bin

run-firm:
> ./bin/FirmSimulation

run-exchange:
> ./bin/ExchangeSimulation
