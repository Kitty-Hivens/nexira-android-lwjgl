# sky

A night sky in one fragment shader, used as a load for a GL implementation on a phone: three layers of stars with colour and twinkle, a Milky Way with dust lanes, a meteor shower from one radiant, a crescent moon that silvers the clouds, volumetric clouds ray marched in a pass of their own, city glow and a mountain ridge.

`run.sh` renders it headless (an EGL pbuffer, no window) through `libMobileGL.so` on the connected phone and writes PNG frames.

Two things this showed about MobileGL on an Adreno 619:

* It compiles and runs a shader of this size at 1280x720, about 40 ms a frame.
* A frame that takes longer than roughly 50 ms is silently dropped by the driver and reads back black, whatever the resolution: the first version of the shader did that. A load meant for a phone has to stay under it.

The clouds make the test heavier on purpose and exercise more of the layer: a ray marched through a slab of 3D fractal noise whose third axis is time (so shapes grow and thin out) under a warp field, with a short march towards the moon at every step for self-shadowing and a forward-scattering phase function for the silver edges. They are drawn into an RGBA16F texture through a framebuffer object, in horizontal strips with the scissor test so that no single draw runs long enough to be dropped, and the sky pass then lays the texture over the stars. On the test phone a frame took about 150 ms for the clouds (16 strips at 640x360) and 130 ms for the sky pass.

