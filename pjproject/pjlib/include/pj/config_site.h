/* SMART SIP - pjproject config for MicroSIP 3.23.7, VS2017, video API on but no video codecs/devices yet,
 * SIP TLS through Windows Schannel (OpenSSL only for DTLS-SRTP), Opus on (built from opus\), no G.729. */
#ifndef __PJ_CONFIG_SITE_H__
#define __PJ_CONFIG_SITE_H__

#define PJ_HAS_IPV6                     1
#define PJ_HAS_SSL_SOCK                 1
#define PJ_SSL_SOCK_IMP                 PJ_SSL_SOCK_IMP_SCHANNEL
#define PJSIP_HAS_TLS_TRANSPORT         1

#define PJMEDIA_HAS_VIDEO               1
#define PJSUA_HAS_VIDEO                 1
#define PJMEDIA_HAS_OPUS_CODEC          1
#define PJMEDIA_HAS_BCG729              0
#define PJMEDIA_HAS_OPENCORE_AMRNB_CODEC 0
#define PJMEDIA_HAS_OPENCORE_AMRWB_CODEC 0
#define PJMEDIA_HAS_SILK_CODEC          0
#define PJMEDIA_HAS_VID_TOOLBOX_CODEC   0
#define PJMEDIA_HAS_OPENH264_CODEC      0
#define PJMEDIA_HAS_VPX_CODEC           0
#define PJMEDIA_VIDEO_DEV_HAS_OPENGL    0
/* video: FFmpeg 6.1 (shared DLLs), SDL2 renderer, DirectShow camera, libyuv */
#define PJMEDIA_HAS_FFMPEG              1
#define PJMEDIA_HAS_FFMPEG_VID_CODEC    1
#define PJMEDIA_HAS_FFMPEG_CODEC_H264   1
#define PJMEDIA_HAS_FFMPEG_CODEC_VP8    1
#define PJMEDIA_HAS_FFMPEG_CODEC_VP9    1
#define PJMEDIA_HAS_LIBAVDEVICE         0
#define PJMEDIA_VIDEO_DEV_HAS_FFMPEG    0
#define PJMEDIA_VIDEO_DEV_HAS_SDL       1
#define PJMEDIA_VIDEO_DEV_SDL_HAS_OPENGL 0
#define PJMEDIA_VIDEO_DEV_HAS_DSHOW     1
#define PJMEDIA_HAS_LIBYUV              1
#define PJMEDIA_VIDEO_DEV_HAS_V4L2      0

#define PJMEDIA_HAS_SRTP                1
/* DTLS-SRTP media keying needs OpenSSL (built from openssl35\). SIP TLS stays on Schannel above. */
#define PJMEDIA_SRTP_HAS_DTLS           1
#define PJMEDIA_HAS_WEBRTC_AEC          1

#define PJSUA_MAX_ACC                   32
#define PJSUA_MAX_CALLS                 32
#define PJ_LOG_MAX_LEVEL                5

#endif
