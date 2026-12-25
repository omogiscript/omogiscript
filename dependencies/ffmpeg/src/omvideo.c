// omvideo.c -- tiny FFmpeg shim for standard/1/Video.os
// ffmpeg.os binds libav* with opaque void*, so the struct fields Video needs (width, height, pts, time base,
// frame data) are unreachable from .os. This shim keeps all of that in C and exposes a flat API.
//
// Build (Windows, clang; MSVC: cl /LD omvideo.c /I... avformat.lib avcodec.lib avutil.lib swscale.lib):
//   clang -shared -O2 omvideo.c -Idependencies/ffmpeg/include -Ldependencies/ffmpeg/lib ^
//         -lavformat -lavcodec -lavutil -lswscale -o dependencies/ffmpeg/bin/omvideo.dll
// Put omvideo.dll next to the FFmpeg DLLs (dependencies/ffmpeg/bin) so the loader finds avformat-62.dll etc.
// Decodes the best video stream to RGBA8 (tightly packed, top-left origin). No audio.
#include <stdint.h>
#include <stdlib.h>
#include <string.h>
#include <libavformat/avformat.h>
#include <libavcodec/avcodec.h>
#include <libswscale/swscale.h>
#include <libavutil/avutil.h>
#include <libavutil/mem.h>
#include <libavutil/rational.h>

#ifdef _WIN32
  #define OMV_API __declspec(dllexport)
#else
  #define OMV_API __attribute__((visibility("default")))
#endif

typedef struct OmVideo {
    AVFormatContext* fmt;
    AVCodecContext* dec;
    AVStream* stream;
    int sidx;
    AVPacket* pkt;
    AVFrame* frame;
    struct SwsContext* sws;
    uint8_t* rgba;
    int w, h;
    double time;        // presentation time of the frame now in rgba (seconds)
    double step;        // 1 / fps, used when a frame carries no timestamp
    int draining;       // decoder flushed at end of file
} OmVideo;

OMV_API void omv_close(OmVideo* v) {
    if (!v) return;
    if (v->sws) sws_freeContext(v->sws);
    if (v->rgba) av_free(v->rgba);
    if (v->frame) av_frame_free(&v->frame);
    if (v->pkt) av_packet_free(&v->pkt);
    if (v->dec) avcodec_free_context(&v->dec);
    if (v->fmt) avformat_close_input(&v->fmt);
    free(v);
}

OMV_API OmVideo* omv_open(const char* path) {
    OmVideo* v = (OmVideo*)calloc(1, sizeof(OmVideo));
    if (!v) return NULL;
    if (avformat_open_input(&v->fmt, path, NULL, NULL) < 0) { v->fmt = NULL; omv_close(v); return NULL; }
    if (avformat_find_stream_info(v->fmt, NULL) < 0) { omv_close(v); return NULL; }

    const AVCodec* codec = NULL;
    v->sidx = av_find_best_stream(v->fmt, AVMEDIA_TYPE_VIDEO, -1, -1, &codec, 0);
    if (v->sidx < 0 || !codec) { omv_close(v); return NULL; }
    v->stream = v->fmt->streams[v->sidx];

    v->dec = avcodec_alloc_context3(codec);
    if (!v->dec) { omv_close(v); return NULL; }
    if (avcodec_parameters_to_context(v->dec, v->stream->codecpar) < 0) { omv_close(v); return NULL; }
    v->dec->thread_count = 0;   // let FFmpeg pick
    if (avcodec_open2(v->dec, codec, NULL) < 0) { omv_close(v); return NULL; }

    v->pkt = av_packet_alloc();
    v->frame = av_frame_alloc();
    if (!v->pkt || !v->frame) { omv_close(v); return NULL; }

    v->w = v->dec->width;
    v->h = v->dec->height;
    if (v->w <= 0 || v->h <= 0) { omv_close(v); return NULL; }
    v->rgba = (uint8_t*)av_malloc((size_t)v->w * (size_t)v->h * 4);
    if (!v->rgba) { omv_close(v); return NULL; }
    memset(v->rgba, 0, (size_t)v->w * (size_t)v->h * 4);

    AVRational fr = v->stream->avg_frame_rate;
    if (fr.num <= 0 || fr.den <= 0) fr = v->stream->r_frame_rate;
    v->step = (fr.num > 0 && fr.den > 0) ? 1.0 / av_q2d(fr) : 1.0 / 30.0;
    return v;
}

OMV_API int omv_width(OmVideo* v)  { return v ? v->w : 0; }
OMV_API int omv_height(OmVideo* v) { return v ? v->h : 0; }
OMV_API double omv_time(OmVideo* v) { return v ? v->time : 0.0; }

OMV_API double omv_fps(OmVideo* v) {
    if (!v) return 0.0;
    return v->step > 0.0 ? 1.0 / v->step : 0.0;
}

// seconds, or -1 when the container does not say
OMV_API double omv_duration(OmVideo* v) {
    if (!v || v->fmt->duration == AV_NOPTS_VALUE) return -1.0;
    return (double)v->fmt->duration / (double)AV_TIME_BASE;
}

// RGBA pixels of the current frame, w*h*4 bytes. Valid until the next omv_next / omv_seek / omv_close.
OMV_API const uint8_t* omv_frame(OmVideo* v) { return v ? v->rgba : NULL; }

// 1 = a decoded frame is in v->frame, 0 = end of stream, -1 = error
static int omv_decode(OmVideo* v) {
    for (;;) {
        int r = avcodec_receive_frame(v->dec, v->frame);
        if (r == 0) return 1;
        if (r == AVERROR_EOF) return 0;
        if (r != AVERROR(EAGAIN)) return -1;
        if (v->draining) return 0;

        // decoder wants input: read packets until one for our stream is accepted
        int fed = 0;
        while (!fed) {
            int rr = av_read_frame(v->fmt, v->pkt);
            if (rr < 0) {
                avcodec_send_packet(v->dec, NULL);   // flush
                v->draining = 1;
                fed = 1;
            } else if (v->pkt->stream_index == v->sidx) {
                avcodec_send_packet(v->dec, v->pkt); // a corrupt packet is skipped, decoding goes on
                av_packet_unref(v->pkt);
                fed = 1;
            } else {
                av_packet_unref(v->pkt);
            }
        }
    }
}

// timestamp of the frame in v->frame, seconds; falls back to previous time + one frame
static double omv_frame_time(OmVideo* v) {
    int64_t ts = v->frame->best_effort_timestamp;
    if (ts == AV_NOPTS_VALUE) ts = v->frame->pts;
    if (ts == AV_NOPTS_VALUE) return v->time + v->step;
    if (v->stream->start_time != AV_NOPTS_VALUE) ts -= v->stream->start_time;
    return (double)ts * av_q2d(v->stream->time_base);
}

// colour-convert v->frame into rgba and release the frame
static int omv_convert(OmVideo* v) {
    AVFrame* f = v->frame;
    if (f->width != v->w || f->height != v->h) {
        uint8_t* nb = (uint8_t*)av_malloc((size_t)f->width * (size_t)f->height * 4);
        if (!nb) { av_frame_unref(f); return 0; }
        av_free(v->rgba);
        v->rgba = nb;
        v->w = f->width;
        v->h = f->height;
    }
    v->sws = sws_getCachedContext(v->sws, f->width, f->height, (enum AVPixelFormat)f->format,
                                  v->w, v->h, AV_PIX_FMT_RGBA, SWS_BILINEAR, NULL, NULL, NULL);
    if (!v->sws) { av_frame_unref(f); return 0; }
    uint8_t* dst[4] = { v->rgba, NULL, NULL, NULL };
    int dstStride[4] = { v->w * 4, 0, 0, 0 };
    sws_scale(v->sws, (const uint8_t* const*)f->data, f->linesize, 0, f->height, dst, dstStride);
    v->time = omv_frame_time(v);
    av_frame_unref(f);
    return 1;
}

// 1 = new frame in omv_frame(), 0 = end of stream, -1 = error
OMV_API int omv_next(OmVideo* v) {
    if (!v) return -1;
    int r = omv_decode(v);
    if (r != 1) return r;
    return omv_convert(v) ? 1 : -1;
}

// Jumps to `sec` and decodes forward to the first frame at or after it, which is left in omv_frame().
// 1 = ok, 0 = failed or past the end.
OMV_API int omv_seek(OmVideo* v, double sec) {
    if (!v) return 0;
    if (sec < 0.0) sec = 0.0;
    int64_t ts = (int64_t)(sec * (double)AV_TIME_BASE);
    if (v->fmt->start_time != AV_NOPTS_VALUE) ts += v->fmt->start_time;
    if (av_seek_frame(v->fmt, -1, ts, AVSEEK_FLAG_BACKWARD) < 0) return 0;
    avcodec_flush_buffers(v->dec);
    v->draining = 0;

    int ok = 0;
    int done = 0;
    int guard = 0;
    while (!done && guard < 100000) {
        int r = omv_decode(v);
        if (r != 1) { done = 1; }
        else if (omv_frame_time(v) + 0.0005 >= sec) { ok = omv_convert(v); done = 1; }
        else { v->time = omv_frame_time(v); av_frame_unref(v->frame); }
        guard++;
    }
    return ok;
}
