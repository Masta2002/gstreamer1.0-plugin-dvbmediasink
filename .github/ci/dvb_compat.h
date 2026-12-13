/* The vendor ioctls of the receivers' DVB API that the linux-libc-headers of
 * the images add (OE-Alliance audio_video_ioctl.patch) and that the plain
 * kernel headers of a desktop build lack. Only for the CI build:
 *   ./configure CPPFLAGS="-include $PWD/.github/ci/dvb_compat.h" */
#include <linux/dvb/audio.h>
#include <linux/dvb/video.h>
#ifndef AUDIO_GET_PTS
#define AUDIO_GET_PTS _IOR('o', 19, __u64)
#endif
#ifndef VIDEO_GET_FRAME_RATE
#define VIDEO_GET_FRAME_RATE _IOR('o', 56, unsigned int)
#endif
