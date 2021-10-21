#ifndef __MINIMP3_WRAPPER_H__
#define __MINIMP3_WRAPPER_H__

#include "minimp3.h"
#include "minimp3_ex.h"

typedef mp3dec_t            Minimp3WrapperMp3dec;
typedef mp3d_sample_t       Minimp3WrapperMp3dSample;
typedef mp3dec_frame_info_t Minimp3WrapperMp3decFrameInfo;
typedef mp3dec_io_t         Minimp3WrapperMp3decIO;
typedef MP3D_ITERATE_CB     MINIMP3_WRAPPER_MP3D_ITERATE_CB;

#ifdef __cplusplus
extern "C"
{
#endif

    typedef struct {
        void (*init)(Minimp3WrapperMp3dec *dec);

        int (*decoderFrame)(Minimp3WrapperMp3dec *dec, const uint8_t *mp3, int mp3Bytes, Minimp3WrapperMp3dSample *pcm, Minimp3WrapperMp3decFrameInfo *info);

        int (*detecBuf)(const uint8_t *buf, size_t bufSize);

        int (*detecCb)(Minimp3WrapperMp3decIO *io, uint8_t *buf, size_t bufSize);

        int (*iterateBuf)(const uint8_t *buf, size_t bufSize, MINIMP3_WRAPPER_MP3D_ITERATE_CB callback, void *userData);

        int (*iterateCb)(Minimp3WrapperMp3decIO *io, uint8_t *buf, size_t bufSize, MINIMP3_WRAPPER_MP3D_ITERATE_CB callback, void *userData);

    } Minimp3DemuxerOp;

    void Minimp3WrapperMp3decInit(Minimp3WrapperMp3dec *dec);

    int Minimp3WrapperMp3decDecodeFrame(Minimp3WrapperMp3dec *dec, const uint8_t *mp3, int mp3Bytes, Minimp3WrapperMp3dSample *pcm, Minimp3WrapperMp3decFrameInfo *info);

    int Minimp3WrapperMp3decDetectBuf(const uint8_t *buf, size_t bufSize);

    int Minimp3WrapperMp3decDetectCb(Minimp3WrapperMp3decIO *io, uint8_t *buf, size_t bufSize);

    int Minimp3WrapperMp3decIterateBuf(const uint8_t *buf, size_t bufSize, MINIMP3_WRAPPER_MP3D_ITERATE_CB callback, void *userData);

    int Minimp3WrapperMp3decIterateCb(Minimp3WrapperMp3decIO *io, uint8_t *buf, size_t bufSize, MINIMP3_WRAPPER_MP3D_ITERATE_CB callback, void *userData);

    Minimp3DemuxerOp Minimp3GetOpt();

#ifdef __cplusplus
}
#endif

#endif