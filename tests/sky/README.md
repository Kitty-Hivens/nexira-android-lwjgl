# sky

A night sky in one fragment shader, used as a load for a GL implementation on a phone: three layers of stars with colour and twinkle, a Milky Way with dust lanes, a meteor shower from one radiant, a crescent moon that silvers the clouds, volumetric clouds ray marched in a pass of their own, city glow and a mountain ridge.

`run.sh` renders it headless (an EGL pbuffer, no window) through `libMobileGL.so` on the connected phone and writes PNG frames.

What this showed about MobileGL on an Adreno 619, timed on the GPU with `GL_TIME_ELAPSED` queries (`glFinish` returns at once on this layer, so wall clock around it measures nothing, and a one pixel `glReadPixels` is what really waits):

* The sky pass at 1280x720 takes about 100 to 115 ms.
* The cloud pass at 640x360 takes about 1.4 to 2.3 s a frame in 32 strips, and its cost follows the cloud cover, since the shadow march only runs where there is cloud.
* The strips must be waited for one by one. Queued as one batch of about 1.5 s the work rendered two frames and then the kernel GPU driver started answering `Resource deadlock would occur` (visible in logcat), after which every frame read back the stale image of the last good one. Cutting the same work into more strips changed nothing until each strip was waited for.

The clouds make the test heavy on purpose and exercise more of the layer: a ray marched through a slab of 3D fractal noise under a warp field, with a short march towards the moon at every step for self-shadowing and a forward-scattering phase function for the silver edges. Time is an axis of the noise of its own (two unrelated fields cross-faded, finer octaves on a faster clock) and every region has a life of its own: it forms, stands, is eaten away raggedly and is gone, so shapes turn into other shapes instead of drifting. The clouds are drawn into an RGBA16F texture through a framebuffer object, in horizontal strips with the scissor test, and the sky pass then lays the texture over the stars.
