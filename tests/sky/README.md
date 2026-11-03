# sky

A night sky in one fragment shader, used as a load for a GL implementation on a phone: three layers of stars with colour and twinkle, a Milky Way with dust lanes, a meteor shower from one radiant, a crescent moon that silvers the clouds, two cloud layers of fractal noise, city glow and a mountain ridge.

`run.sh` renders it headless (an EGL pbuffer, no window) through `libMobileGL.so` on the connected phone and writes PNG frames.

Two things this showed about MobileGL on an Adreno 619:

* It compiles and runs a shader of this size at 1280x720, about 40 ms a frame.
* A frame that takes longer than roughly 50 ms is silently dropped by the driver and reads back black, whatever the resolution: the first version of the shader did that. A load meant for a phone has to stay under it.
