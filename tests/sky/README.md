# sky

A night sky in one fragment shader, used as a load for a GL implementation on a phone: three layers of stars with colour and twinkle, a Milky Way with dust lanes, a meteor shower from one radiant, a crescent moon that silvers the clouds, volumetric clouds ray marched in a pass of their own, city glow and a mountain ridge.

`run.sh` renders it headless (an EGL pbuffer, no window) through `libMobileGL.so` on the connected phone and writes PNG frames.

What this showed about MobileGL on an Adreno 619, timed on the GPU with `GL_TIME_ELAPSED` queries (`glFinish` returns at once on this layer, so wall clock around it measures nothing):

* The sky pass at 1280x720 takes about 100 to 115 ms.
* The cloud pass at 640x360 (32 strips) takes about 630 to 760 ms a frame and every frame comes out right.
* A cloud shader that took about 1.5 s a frame rendered two frames and then the kernel GPU driver started answering `Resource deadlock would occur` (visible in logcat), after which every frame read back the stale image of the last good one. Cutting the same work into 90 strips instead of 32 changed nothing, so the limit is on the length of the batch and not on a single draw.

The clouds make the test heavy on purpose and exercise more of the layer: a ray marched through a slab of 3D fractal noise under a warp field, with a short march towards the moon at every step for self-shadowing and a forward-scattering phase function for the silver edges. Time only moves the noise coordinates here, so the field drifts and is stirred but does not form or dissolve. They are drawn into an RGBA16F texture through a framebuffer object, in horizontal strips with the scissor test, and the sky pass then lays the texture over the stars.
