/* Unit tests of the H.264 / H.265 helpers of dvbvideosink: avcC and hvcC
 * parsing, the NAL length conversion and the level limit. The sink source is
 * included, so its static functions are reachable; nothing opens a device.
 * Build (after configure + make, from the build directory):
 *   cc -DHAVE_CONFIG_H -I. -I<srcdir> [-include dvb_compat.h] \
 *      <srcdir>/.github/ci/test_videosink.c <srcdir>/common.c gstdvbsink-marshal.c \
 *      $(pkg-config --cflags --libs gstreamer-1.0 gstreamer-base-1.0) -o test_videosink
 * Exit code 0: all passed. */
#include "../../gstdvbvideosink.c"

static int failed, passed;

#define CHECK(cond, ...) do { \
	if (cond) { passed++; } \
	else { failed++; printf("FAIL %s:%d: ", __FILE__, __LINE__); printf(__VA_ARGS__); printf("\n"); } \
} while (0)

/* an SPS NAL unit (type 7) of the given profile and level, len bytes */
static void make_sps(guint8 *sps, guint len, guint8 profile, guint8 level)
{
	guint i;
	sps[0] = 0x67;
	sps[1] = profile;
	sps[2] = 0x00;
	sps[3] = level;
	for (i = 4; i < len; i++)
		sps[i] = (guint8)(0x10 + i);
}

static gsize put_set(guint8 *p, const guint8 *nal, guint len)
{
	p[0] = len >> 8;
	p[1] = len & 0xff;
	memcpy(p + 2, nal, len);
	return 2 + len;
}

/* count Annex B start codes 00 00 00 01 */
static guint count_startcodes(const guint8 *p, guint len)
{
	guint i, n = 0;
	for (i = 0; i + 4 <= len; i++)
	{
		if (!p[i] && !p[i + 1] && !p[i + 2] && p[i + 3] == 1)
			n++;
	}
	return n;
}

static void test_avcc(GstDVBVideoSink *self)
{
	guint8 rec[512], out[PARAM_SETS_MAX], sps1[20], sps2[24], pps1[5] = { 0x68, 1, 2, 3, 4 }, pps2[6] = { 0x68, 5, 6, 7, 8, 9 };
	gsize n = 0;
	gint nal = 0, r;

	/* two SPS and two PPS, 4 byte NAL lengths */
	make_sps(sps1, sizeof(sps1), 100, 40);
	make_sps(sps2, sizeof(sps2), 77, 31);
	rec[n++] = 1; rec[n++] = 100; rec[n++] = 0; rec[n++] = 40; rec[n++] = 0xff;
	rec[n++] = 0xe0 | 2;
	n += put_set(rec + n, sps1, sizeof(sps1));
	n += put_set(rec + n, sps2, sizeof(sps2));
	rec[n++] = 2;
	n += put_set(rec + n, pps1, sizeof(pps1));
	n += put_set(rec + n, pps2, sizeof(pps2));
	r = h264_avcc_parse(self, rec, n, out, &nal);
	CHECK(r == 4 * 4 + 20 + 24 + 5 + 6, "avcC 2 SPS + 2 PPS: %d bytes", r);
	CHECK(nal == 4, "avcC NAL length size %d", nal);
	CHECK(r > 0 && count_startcodes(out, r) == 4, "avcC: 4 start codes");
	CHECK(r >= 10 && memcmp(out + 4, sps1, 4) == 0 && memcmp(out + r - 6, pps2, 6) == 0, "avcC: sets in order");

	/* 2 byte NAL lengths */
	rec[4] = 0xfd;
	r = h264_avcc_parse(self, rec, n, out, &nal);
	CHECK(nal == 2, "avcC lengthSizeMinusOne 1: %d", nal);

	/* no avcC */
	CHECK(h264_avcc_parse(self, rec, 6, out, &nal) == -1, "avcC of 6 bytes");
	rec[0] = 0;
	CHECK(h264_avcc_parse(self, rec, n, out, &nal) == -1, "avcC version 0");
	rec[0] = 1;

	/* avc3: no parameter sets */
	{
		guint8 avc3[7] = { 1, 100, 0, 40, 0xff, 0xe0, 0 };
		r = h264_avcc_parse(self, avc3, sizeof(avc3), out, &nal);
		CHECK(r == 0 && nal == 4, "avc3: %d bytes, NAL length %d", r, nal);
	}

	/* an SPS length past the end: nothing copied, no overread */
	{
		guint8 bad[9] = { 1, 100, 0, 40, 0xff, 0xe1, 0xff, 0xff, 0x67 };
		r = h264_avcc_parse(self, bad, sizeof(bad), out, &nal);
		CHECK(r == 0, "SPS of 65535 bytes in 9 byte avcC: %d", r);
	}

	/* more sets than the PES header buffer holds: bounded */
	{
		static guint8 big[32 * 102 + 16];
		guint8 sps[100];
		guint i;
		n = 0;
		big[n++] = 1; big[n++] = 100; big[n++] = 0; big[n++] = 40; big[n++] = 0xff;
		big[n++] = 0xe0 | 31;
		make_sps(sps, sizeof(sps), 100, 40);
		for (i = 0; i < 31; i++)
			n += put_set(big + n, sps, sizeof(sps));
		big[n++] = 0;
		r = h264_avcc_parse(self, big, n, out, &nal);
		CHECK(r > 0 && r <= PARAM_SETS_MAX, "31 SPS of 100 bytes: %d bytes (max %d)", r, PARAM_SETS_MAX);
		CHECK(r == (PARAM_SETS_MAX / 104) * 104, "31 SPS: as many as fit, %d", r);
	}
}

static void test_level(GstDVBVideoSink *self)
{
	guint8 sps[16];
	make_sps(sps, sizeof(sps), 100, 51);
	h264_limit_level(self, sps, sizeof(sps));
#ifdef LIMIT_H264_LEVEL
	CHECK(sps[3] == 41, "level 5.1 limited to 4.1: %d", sps[3]);
#else
	CHECK(sps[3] == 51, "level 5.1 kept: %d", sps[3]);
#endif
	make_sps(sps, sizeof(sps), 100, 40);
	h264_limit_level(self, sps, sizeof(sps));
	CHECK(sps[3] == 40, "level 4.0 kept: %d", sps[3]);
	/* not an SPS: untouched */
	sps[0] = 0x68;
	sps[3] = 51;
	h264_limit_level(self, sps, sizeof(sps));
	CHECK(sps[3] == 51, "PPS untouched: %d", sps[3]);
}

static void test_hvcc(GstDVBVideoSink *self)
{
	guint8 rec[256], out[PARAM_SETS_MAX];
	guint8 vps[6] = { 0x40, 1, 2, 3, 4, 5 }, sps[8] = { 0x42, 1, 2, 3, 4, 5, 6, 7 }, pps[4] = { 0x44, 1, 2, 3 }, sei[3] = { 0x4e, 1, 2 };
	gsize n = 23;
	gint nal = 0, r;
	memset(rec, 0, sizeof(rec));
	rec[0] = 1;
	rec[21] = 0xfc | 3;
	rec[22] = 4;
	rec[n++] = 32; rec[n++] = 0; rec[n++] = 1; n += put_set(rec + n, vps, sizeof(vps));
	rec[n++] = 33; rec[n++] = 0; rec[n++] = 1; n += put_set(rec + n, sps, sizeof(sps));
	rec[n++] = 34; rec[n++] = 0; rec[n++] = 1; n += put_set(rec + n, pps, sizeof(pps));
	rec[n++] = 39; rec[n++] = 0; rec[n++] = 1; n += put_set(rec + n, sei, sizeof(sei));
	r = h265_hvcc_parse(self, rec, n, out, &nal);
	CHECK(r == 3 * 4 + 6 + 8 + 4, "hvcC VPS/SPS/PPS, SEI left out: %d bytes", r);
	CHECK(nal == 4, "hvcC NAL length size %d", nal);
	CHECK(h265_hvcc_parse(self, rec, 22, out, &nal) == -1, "hvcC of 22 bytes");
	/* cut in the second array */
	r = h265_hvcc_parse(self, rec, 23 + 3 + 2 + 6 + 3 + 2 + 3, out, &nal);
	CHECK(r == 4 + 6, "hvcC cut in the SPS: VPS kept, %d bytes", r);
}

static void test_nal(GstDVBVideoSink *self)
{
	guint8 frame[64];
	GstBuffer *in, *out;
	GstMapInfo map;
	gsize n = 0;

	/* two NAL units with 4 byte lengths */
	frame[n++] = 0; frame[n++] = 0; frame[n++] = 0; frame[n++] = 3; frame[n++] = 0x65; frame[n++] = 0xaa; frame[n++] = 0xbb;
	frame[n++] = 0; frame[n++] = 0; frame[n++] = 0; frame[n++] = 2; frame[n++] = 0x41; frame[n++] = 0xcc;
	in = gst_buffer_new_allocate(NULL, n, NULL);
	gst_buffer_fill(in, 0, frame, n);
	GST_BUFFER_PTS(in) = 1234 * GST_MSECOND;
	self->h264_nal_len_size = 4;
	out = nal_lengths_to_startcodes(self, in, frame, n);
	CHECK(out != NULL, "4 byte lengths converted");
	if (out)
	{
		static const guint8 want[] = { 0, 0, 0, 1, 0x65, 0xaa, 0xbb, 0, 0, 0, 1, 0x41, 0xcc };
		gst_buffer_map(out, &map, GST_MAP_READ);
		CHECK(map.size == sizeof(want) && !memcmp(map.data, want, sizeof(want)), "4 byte lengths -> start codes");
		gst_buffer_unmap(out, &map);
		CHECK(GST_BUFFER_PTS(out) == 1234 * GST_MSECOND, "PTS kept");
		gst_buffer_unref(out);
	}

	/* a broken second length: the first NAL unit is passed on */
	frame[10] = 0x40;
	out = nal_lengths_to_startcodes(self, in, frame, n);
	CHECK(out && gst_buffer_get_size(out) == 4 + 3, "broken length: first NAL kept (%" G_GSIZE_FORMAT ")", out ? gst_buffer_get_size(out) : 0);
	if (out)
		gst_buffer_unref(out);
	frame[10] = 2;

	/* nothing complete: NULL, the input is written as it is */
	out = nal_lengths_to_startcodes(self, in, frame, 3);
	CHECK(out == NULL, "3 bytes, no complete NAL: NULL");
	gst_buffer_unref(in);

	/* 2 byte lengths: 3 byte start codes */
	n = 0;
	frame[n++] = 0; frame[n++] = 2; frame[n++] = 0x65; frame[n++] = 0x11;
	frame[n++] = 0; frame[n++] = 1; frame[n++] = 0x41;
	in = gst_buffer_new_allocate(NULL, n, NULL);
	gst_buffer_fill(in, 0, frame, n);
	self->h264_nal_len_size = 2;
	out = nal_lengths_to_startcodes(self, in, frame, n);
	if (out)
	{
		static const guint8 want[] = { 0, 0, 1, 0x65, 0x11, 0, 0, 1, 0x41 };
		gst_buffer_map(out, &map, GST_MAP_READ);
		CHECK(map.size == sizeof(want) && !memcmp(map.data, want, sizeof(want)), "2 byte lengths -> 3 byte start codes");
		gst_buffer_unmap(out, &map);
		gst_buffer_unref(out);
	}
	else
		CHECK(0, "2 byte lengths converted");
	gst_buffer_unref(in);
}

int main(int argc, char **argv)
{
	GstDVBVideoSink *self;
	gst_init(&argc, &argv);
	self = g_object_new(GST_TYPE_DVBVIDEOSINK, NULL);
	test_avcc(self);
	test_level(self);
	test_hvcc(self);
	test_nal(self);
	gst_object_unref(self);
	printf("dvbvideosink: %d passed, %d failed (version %s)\n", passed, failed, PLUGIN_VERSION);
	return failed ? 1 : 0;
}
