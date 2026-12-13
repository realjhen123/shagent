cp -n src/config.h.example src/config.h
cmake -B build -S .
cd build
make -j4