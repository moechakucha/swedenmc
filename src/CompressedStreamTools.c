#include "CompressedStreamTools.h"
#include "NBTBase.h"
#include <stdlib.h>
#include <string.h>
#include <zlib.h>

NBTTagCompound *CompressedStreamTools_func_1141_a(DataStream *in) {
    NBTBase *var1 = NBTBase_readTag(in);
    if (var1 == NULL)
        return NULL;
    if (NBT_getType(var1) == 10) {
        return (NBTTagCompound *)var1;
    }

    NBT_free(var1);
    return NULL;
}

void CompressedStreamTools_func_1139_a(NBTTagCompound *tag, DataStream *out) {
    NBTBase_writeTag((NBTBase *)tag, out);
}

static int gzip_header_size(const uint8_t *buf, long len) {
    int flg;
    int off = 10;
    if (len < 18 || buf[0] != 0x1f || buf[1] != 0x8b || buf[2] != 8)
        return -1;
    flg = buf[3];
    if (flg & 4) {
        if (off + 2 > (int)len)
            return -1;
        off += 2 + (buf[off] | (buf[off + 1] << 8));
    }
    if (flg & 8) {
        while (off < (int)len && buf[off])
            ++off;
        ++off;
    }
    if (flg & 16) {
        while (off < (int)len && buf[off])
            ++off;
        ++off;
    }
    if (flg & 2)
        off += 2;
    return (off <= (int)len) ? off : -1;
}

NBTTagCompound *CompressedStreamTools_func_1138_a(FILE *in) {

    fseek(in, 0, SEEK_END);
    long fileLen = ftell(in);
    fseek(in, 0, SEEK_SET);
    if (fileLen <= 0)
        return NULL;

    uint8_t *compBuf = (uint8_t *)malloc((size_t)fileLen);
    if ((long)fread(compBuf, 1, (size_t)fileLen, in) != fileLen) {
        free(compBuf);
        return NULL;
    }

    int hdr = gzip_header_size(compBuf, fileLen);
    if (hdr < 0) {
        free(compBuf);
        return NULL;
    }

    z_stream strm;
    memset(&strm, 0, sizeof(strm));
    strm.next_in = compBuf + hdr;
    strm.avail_in = (uInt)(fileLen - hdr);
    if (inflateInit2(&strm, -15) != Z_OK) {
        free(compBuf);
        return NULL;
    }

    int cap = (int)fileLen * 4 + 1024;
    uint8_t *decompBuf = (uint8_t *)malloc(cap);
    strm.next_out = decompBuf;
    strm.avail_out = (uInt)cap;
    int ret;
    while ((ret = inflate(&strm, Z_FINISH)) == Z_BUF_ERROR) {
        int used = cap - (int)strm.avail_out;
        cap *= 2;
        decompBuf = (uint8_t *)realloc(decompBuf, cap);
        strm.next_out = decompBuf + used;
        strm.avail_out = (uInt)(cap - used);
    }
    int decompLen = cap - (int)strm.avail_out;
    inflateEnd(&strm);
    free(compBuf);

    if (ret != Z_STREAM_END) {
        free(decompBuf);
        return NULL;
    }

    DataStream ds = DataStream_fromBuffer(decompBuf, (size_t)decompLen);
    NBTTagCompound *result = CompressedStreamTools_func_1141_a(&ds);
    free(decompBuf);
    return result;
}

void CompressedStreamTools_writeGzippedCompoundToOutputStream(NBTTagCompound *tag, FILE *out) {

    int cap = 65536;
    uint8_t *rawBuf = (uint8_t *)malloc(cap);
    DataStream ds = DataStream_fromBuffer(rawBuf, (size_t)cap);
    CompressedStreamTools_func_1139_a(tag, &ds);

    uLongf compBound = compressBound((uLong)ds.pos) + 64;
    uint8_t *compBuf = (uint8_t *)malloc((size_t)compBound);

    z_stream strm;
    memset(&strm, 0, sizeof(strm));
    strm.next_in = rawBuf;
    strm.avail_in = (uInt)ds.pos;

    if (deflateInit2(&strm, Z_BEST_COMPRESSION, Z_DEFLATED, -15, 8, Z_DEFAULT_STRATEGY) != Z_OK) {
        free(rawBuf);
        free(compBuf);
        return;
    }
    strm.next_out = compBuf;
    strm.avail_out = (uInt)compBound;
    deflate(&strm, Z_FINISH);
    uLong compLen = compBound - strm.avail_out;
    deflateEnd(&strm);

    {
        static const uint8_t gzHead[10] = {0x1f, 0x8b, 0x08, 0x00, 0, 0, 0, 0, 0x00, 0xff};
        uint32_t crc = (uint32_t)crc32(0, rawBuf, (size_t)ds.pos);
        uint32_t isize = (uint32_t)ds.pos;
        uint8_t tail[8];
        tail[0] = (uint8_t)(crc & 0xff);
        tail[1] = (uint8_t)((crc >> 8) & 0xff);
        tail[2] = (uint8_t)((crc >> 16) & 0xff);
        tail[3] = (uint8_t)((crc >> 24) & 0xff);
        tail[4] = (uint8_t)(isize & 0xff);
        tail[5] = (uint8_t)((isize >> 8) & 0xff);
        tail[6] = (uint8_t)((isize >> 16) & 0xff);
        tail[7] = (uint8_t)((isize >> 24) & 0xff);
        fwrite(gzHead, 1, sizeof(gzHead), out);
        fwrite(compBuf, 1, (size_t)compLen, out);
        fwrite(tail, 1, sizeof(tail), out);
    }

    free(rawBuf);
    free(compBuf);
}
