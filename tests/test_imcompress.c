/*
 * Tests for imcompress.c - image compression/decompression
 */

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <math.h>
#include "fitsio.h"
#include "test_macros.h"

#define test_path "test_imcompress.fits"
#define test_path2 "test_imcompress2.fits"

/*
 * Helper to create a simple test image
 */
static void
create_test_image(fitsfile **fptr, int bitpix, long nx, long ny, int *status)
{
	long naxes[2] = { nx, ny };

	fits_create_file(fptr, "!" test_path, status);
	fail_if(*status != 0);

	fits_create_img(*fptr, bitpix, 2, naxes, status);
	fail_if(*status != 0);
}

/*
 * Test setting and getting compression type
 */
static void
test_compression_type(void)
{
	fitsfile *fptr;
	int status = 0;
	int ctype;

	create_test_image(&fptr, SHORT_IMG, 64, 64, &status);

	/* Test RICE compression */
	fits_set_compression_type(fptr, RICE_1, &status);
	fail_if(status != 0);

	fits_get_compression_type(fptr, &ctype, &status);
	fail_if(status != 0);
	fail_if(ctype != RICE_1);

	/* Test GZIP compression */
	fits_set_compression_type(fptr, GZIP_1, &status);
	fail_if(status != 0);

	fits_get_compression_type(fptr, &ctype, &status);
	fail_if(status != 0);
	fail_if(ctype != GZIP_1);

	/* Test GZIP_2 compression */
	fits_set_compression_type(fptr, GZIP_2, &status);
	fail_if(status != 0);

	fits_get_compression_type(fptr, &ctype, &status);
	fail_if(status != 0);
	fail_if(ctype != GZIP_2);

	/* Test PLIO compression */
	fits_set_compression_type(fptr, PLIO_1, &status);
	fail_if(status != 0);

	fits_get_compression_type(fptr, &ctype, &status);
	fail_if(status != 0);
	fail_if(ctype != PLIO_1);

	/* Test HCOMPRESS */
	fits_set_compression_type(fptr, HCOMPRESS_1, &status);
	fail_if(status != 0);

	fits_get_compression_type(fptr, &ctype, &status);
	fail_if(status != 0);
	fail_if(ctype != HCOMPRESS_1);

	fits_close_file(fptr, &status);
	fail_if(status != 0);
}

/*
 * Test setting and getting tile dimensions
 */
static void
test_tile_dimensions(void)
{
	fitsfile *fptr;
	int status = 0;
	long dims_in[2] = { 32, 32 };
	long dims_out[2] = { 0, 0 };

	create_test_image(&fptr, SHORT_IMG, 64, 64, &status);

	fits_set_tile_dim(fptr, 2, dims_in, &status);
	fail_if(status != 0);

	fits_get_tile_dim(fptr, 2, dims_out, &status);
	fail_if(status != 0);
	fail_if(dims_out[0] != 32);
	fail_if(dims_out[1] != 32);

	fits_close_file(fptr, &status);
	fail_if(status != 0);
}

/*
 * Test setting and getting quantize level
 */
static void
test_quantize_level(void)
{
	fitsfile *fptr;
	int status = 0;
	float qlevel;

	create_test_image(&fptr, SHORT_IMG, 64, 64, &status);

	fits_set_quantize_level(fptr, 16.0f, &status);
	fail_if(status != 0);

	fits_get_quantize_level(fptr, &qlevel, &status);
	fail_if(status != 0);
	fail_if(fabs(qlevel - 16.0f) > 0.001f);

	fits_close_file(fptr, &status);
	fail_if(status != 0);
}

/*
 * Test setting and getting noise bits
 */
static void
test_noise_bits(void)
{
	fitsfile *fptr;
	int status = 0;
	int noisebits;

	create_test_image(&fptr, SHORT_IMG, 64, 64, &status);

	fits_set_noise_bits(fptr, 4, &status);
	fail_if(status != 0);

	fits_get_noise_bits(fptr, &noisebits, &status);
	fail_if(status != 0);
	fail_if(noisebits != 4);

	fits_close_file(fptr, &status);
	fail_if(status != 0);
}

/*
 * Test RICE compression roundtrip with short image
 */
static void
test_rice_compress_short(void)
{
	fitsfile *infptr, *outfptr;
	int status = 0;
	long naxes[2] = { 64, 64 };
	short *original, *decompressed;
	int i, is_compressed;

	original = malloc(64 * 64 * sizeof *original);
	decompressed = malloc(64 * 64 * sizeof *decompressed);
	fail_if(original == NULL || decompressed == NULL);

	/* Create gradient data */
	for (i = 0; i < 64 * 64; i += 1) {
		original[i] = (short)(i % 1000);
	}

	/* Create input image */
	fits_create_file(&infptr, "!" test_path, &status);
	fail_if(status != 0);
	fits_create_img(infptr, SHORT_IMG, 2, naxes, &status);
	fail_if(status != 0);
	fits_write_img(infptr, TSHORT, 1, 64 * 64, original, &status);
	fail_if(status != 0);
	fits_close_file(infptr, &status);
	fail_if(status != 0);

	/* Open for reading and compress to new file */
	fits_open_file(&infptr, test_path, READONLY, &status);
	fail_if(status != 0);

	fits_create_file(&outfptr, "!" test_path2, &status);
	fail_if(status != 0);

	fits_set_compression_type(outfptr, RICE_1, &status);
	fail_if(status != 0);

	fits_img_compress(infptr, outfptr, &status);
	fail_if(status != 0);

	fits_close_file(infptr, &status);
	fits_close_file(outfptr, &status);
	fail_if(status != 0);

	/* Verify compressed file - compressed image is in HDU 2 */
	fits_open_file(&outfptr, test_path2, READONLY, &status);
	fail_if(status != 0);

	fits_movabs_hdu(outfptr, 2, NULL, &status);
	fail_if(status != 0);

	is_compressed = fits_is_compressed_image(outfptr, &status);
	fail_if(status != 0);
	fail_if(is_compressed != 1);

	/* Read back decompressed data */
	fits_read_img(outfptr, TSHORT, 1, 64 * 64, NULL, decompressed, NULL,
		&status);
	fail_if(status != 0);

	/* Verify lossless roundtrip */
	for (i = 0; i < 64 * 64; i += 1) {
		fail_if(decompressed[i] != original[i]);
	}

	fits_close_file(outfptr, &status);
	fail_if(status != 0);

	free(original);
	free(decompressed);
}

/*
 * Test GZIP compression roundtrip
 */
static void
test_gzip_compress(void)
{
	fitsfile *infptr, *outfptr;
	int status = 0;
	long naxes[2] = { 32, 32 };
	int *original, *decompressed;
	int i;

	original = malloc(32 * 32 * sizeof *original);
	decompressed = malloc(32 * 32 * sizeof *decompressed);
	fail_if(original == NULL || decompressed == NULL);

	/* Create test data */
	for (i = 0; i < 32 * 32; i += 1) {
		original[i] = i * 100;
	}

	/* Create input image */
	fits_create_file(&infptr, "!" test_path, &status);
	fail_if(status != 0);
	fits_create_img(infptr, LONG_IMG, 2, naxes, &status);
	fail_if(status != 0);
	fits_write_img(infptr, TINT, 1, 32 * 32, original, &status);
	fail_if(status != 0);
	fits_close_file(infptr, &status);
	fail_if(status != 0);

	/* Compress with GZIP */
	fits_open_file(&infptr, test_path, READONLY, &status);
	fail_if(status != 0);

	fits_create_file(&outfptr, "!" test_path2, &status);
	fail_if(status != 0);

	fits_set_compression_type(outfptr, GZIP_1, &status);
	fail_if(status != 0);

	fits_img_compress(infptr, outfptr, &status);
	fail_if(status != 0);

	fits_close_file(infptr, &status);
	fits_close_file(outfptr, &status);
	fail_if(status != 0);

	/* Read back - compressed image is in HDU 2 */
	fits_open_file(&outfptr, test_path2, READONLY, &status);
	fail_if(status != 0);

	fits_movabs_hdu(outfptr, 2, NULL, &status);
	fail_if(status != 0);

	fits_read_img(outfptr, TINT, 1, 32 * 32, NULL, decompressed, NULL,
		&status);
	fail_if(status != 0);

	/* Verify lossless */
	for (i = 0; i < 32 * 32; i += 1) {
		fail_if(decompressed[i] != original[i]);
	}

	fits_close_file(outfptr, &status);
	fail_if(status != 0);

	free(original);
	free(decompressed);
}

/*
 * Test PLIO compression (good for mask images)
 */
static void
test_plio_compress(void)
{
	fitsfile *infptr, *outfptr;
	int status = 0;
	long naxes[2] = { 64, 64 };
	short *original, *decompressed;
	int i;

	original = malloc(64 * 64 * sizeof *original);
	decompressed = malloc(64 * 64 * sizeof *decompressed);
	fail_if(original == NULL || decompressed == NULL);

	/* Create mask-like data (mostly zeros with some ones) */
	for (i = 0; i < 64 * 64; i += 1) {
		original[i] = (i % 10 == 0) ? 1 : 0;
	}

	/* Create input image */
	fits_create_file(&infptr, "!" test_path, &status);
	fail_if(status != 0);
	fits_create_img(infptr, SHORT_IMG, 2, naxes, &status);
	fail_if(status != 0);
	fits_write_img(infptr, TSHORT, 1, 64 * 64, original, &status);
	fail_if(status != 0);
	fits_close_file(infptr, &status);
	fail_if(status != 0);

	/* Compress with PLIO */
	fits_open_file(&infptr, test_path, READONLY, &status);
	fail_if(status != 0);

	fits_create_file(&outfptr, "!" test_path2, &status);
	fail_if(status != 0);

	fits_set_compression_type(outfptr, PLIO_1, &status);
	fail_if(status != 0);

	fits_img_compress(infptr, outfptr, &status);
	fail_if(status != 0);

	fits_close_file(infptr, &status);
	fits_close_file(outfptr, &status);
	fail_if(status != 0);

	/* Read back - compressed image is in HDU 2 */
	fits_open_file(&outfptr, test_path2, READONLY, &status);
	fail_if(status != 0);

	fits_movabs_hdu(outfptr, 2, NULL, &status);
	fail_if(status != 0);

	fits_read_img(outfptr, TSHORT, 1, 64 * 64, NULL, decompressed, NULL,
		&status);
	fail_if(status != 0);

	/* Verify lossless */
	for (i = 0; i < 64 * 64; i += 1) {
		fail_if(decompressed[i] != original[i]);
	}

	fits_close_file(outfptr, &status);
	fail_if(status != 0);

	free(original);
	free(decompressed);
}

/*
 * Test HCOMPRESS compression
 */
static void
test_hcompress_compress(void)
{
	fitsfile *infptr, *outfptr;
	int status = 0;
	long naxes[2] = { 64, 64 };
	int *original, *decompressed;
	int i;

	original = malloc(64 * 64 * sizeof *original);
	decompressed = malloc(64 * 64 * sizeof *decompressed);
	fail_if(original == NULL || decompressed == NULL);

	/* Create gradient data */
	for (i = 0; i < 64 * 64; i += 1) {
		original[i] = (i % 64) + (i / 64) * 100;
	}

	/* Create input image */
	fits_create_file(&infptr, "!" test_path, &status);
	fail_if(status != 0);
	fits_create_img(infptr, LONG_IMG, 2, naxes, &status);
	fail_if(status != 0);
	fits_write_img(infptr, TINT, 1, 64 * 64, original, &status);
	fail_if(status != 0);
	fits_close_file(infptr, &status);
	fail_if(status != 0);

	/* Compress with HCOMPRESS */
	fits_open_file(&infptr, test_path, READONLY, &status);
	fail_if(status != 0);

	fits_create_file(&outfptr, "!" test_path2, &status);
	fail_if(status != 0);

	fits_set_compression_type(outfptr, HCOMPRESS_1, &status);
	fail_if(status != 0);

	fits_img_compress(infptr, outfptr, &status);
	fail_if(status != 0);

	fits_close_file(infptr, &status);
	fits_close_file(outfptr, &status);
	fail_if(status != 0);

	/* Read back - compressed image is in HDU 2 */
	fits_open_file(&outfptr, test_path2, READONLY, &status);
	fail_if(status != 0);

	fits_movabs_hdu(outfptr, 2, NULL, &status);
	fail_if(status != 0);

	fits_read_img(outfptr, TINT, 1, 64 * 64, NULL, decompressed, NULL,
		&status);
	fail_if(status != 0);

	/* Verify lossless (with default settings) */
	for (i = 0; i < 64 * 64; i += 1) {
		fail_if(decompressed[i] != original[i]);
	}

	fits_close_file(outfptr, &status);
	fail_if(status != 0);

	free(original);
	free(decompressed);
}

/*
 * Test fits_is_compressed_image on uncompressed image
 */
static void
test_is_compressed_uncompressed(void)
{
	fitsfile *fptr;
	int status = 0;
	int is_compressed;

	create_test_image(&fptr, SHORT_IMG, 32, 32, &status);

	is_compressed = fits_is_compressed_image(fptr, &status);
	fail_if(status != 0);
	fail_if(is_compressed != 0);

	fits_close_file(fptr, &status);
	fail_if(status != 0);
}

/*
 * Test byte image compression
 */
static void
test_compress_byte_image(void)
{
	fitsfile *infptr, *outfptr;
	int status = 0;
	long naxes[2] = { 32, 32 };
	unsigned char *original, *decompressed;
	int i;

	original = malloc(32 * 32 * sizeof *original);
	decompressed = malloc(32 * 32 * sizeof *decompressed);
	fail_if(original == NULL || decompressed == NULL);

	/* Create test data */
	for (i = 0; i < 32 * 32; i += 1) {
		original[i] = (unsigned char)(i % 256);
	}

	/* Create input image */
	fits_create_file(&infptr, "!" test_path, &status);
	fail_if(status != 0);
	fits_create_img(infptr, BYTE_IMG, 2, naxes, &status);
	fail_if(status != 0);
	fits_write_img(infptr, TBYTE, 1, 32 * 32, original, &status);
	fail_if(status != 0);
	fits_close_file(infptr, &status);
	fail_if(status != 0);

	/* Compress */
	fits_open_file(&infptr, test_path, READONLY, &status);
	fail_if(status != 0);

	fits_create_file(&outfptr, "!" test_path2, &status);
	fail_if(status != 0);

	fits_set_compression_type(outfptr, RICE_1, &status);
	fail_if(status != 0);

	fits_img_compress(infptr, outfptr, &status);
	fail_if(status != 0);

	fits_close_file(infptr, &status);
	fits_close_file(outfptr, &status);
	fail_if(status != 0);

	/* Read back - compressed image is in HDU 2 */
	fits_open_file(&outfptr, test_path2, READONLY, &status);
	fail_if(status != 0);

	fits_movabs_hdu(outfptr, 2, NULL, &status);
	fail_if(status != 0);

	fits_read_img(outfptr, TBYTE, 1, 32 * 32, NULL, decompressed, NULL,
		&status);
	fail_if(status != 0);

	/* Verify */
	for (i = 0; i < 32 * 32; i += 1) {
		fail_if(decompressed[i] != original[i]);
	}

	fits_close_file(outfptr, &status);
	fail_if(status != 0);

	free(original);
	free(decompressed);
}

/*
 * Test dither seed setting
 */
static void
test_dither_seed(void)
{
	fitsfile *fptr;
	int status = 0;
	int seed;

	create_test_image(&fptr, SHORT_IMG, 32, 32, &status);

	fits_set_dither_seed(fptr, 1234, &status);
	fail_if(status != 0);

	fits_get_dither_seed(fptr, &seed, &status);
	fail_if(status != 0);
	fail_if(seed != 1234);

	fits_close_file(fptr, &status);
	fail_if(status != 0);
}

/*
 * Helper: write a 64 x 64 floating point image (a gradient with some
 * pixel to pixel scatter, so that the tiles get quantized) to test_path
 * and compress it into test_path2 with the given dithering method and
 * dithering seed request: 0 = take the seed from the system clock (the
 * default), negative = take it from the checksum of the first tile,
 * 1 to 10000 = use that seed.
 */
static void
compress_float_image(float *original, int method, int seed)
{
	fitsfile *infptr, *outfptr;
	int status = 0;
	long naxes[2] = { 64, 64 };
	int i;

	for (i = 0; i < 64 * 64; i += 1) {
		original[i] = (float)(i % 64)
			+ (float)((i * 7919) % 101) / 101.0f;
	}

	fits_create_file(&infptr, "!" test_path, &status);
	fail_if(status != 0);
	fits_create_img(infptr, FLOAT_IMG, 2, naxes, &status);
	fail_if(status != 0);
	fits_write_img(infptr, TFLOAT, 1, 64 * 64, original, &status);
	fail_if(status != 0);
	fits_close_file(infptr, &status);
	fail_if(status != 0);

	fits_open_file(&infptr, test_path, READONLY, &status);
	fail_if(status != 0);

	fits_create_file(&outfptr, "!" test_path2, &status);
	fail_if(status != 0);

	fits_set_compression_type(outfptr, RICE_1, &status);
	fail_if(status != 0);
	fits_set_quantize_method(outfptr, method, &status);
	fail_if(status != 0);
	fits_set_dither_seed(outfptr, seed, &status);
	fail_if(status != 0);

	fits_img_compress(infptr, outfptr, &status);
	fail_if(status != 0);

	fits_close_file(infptr, &status);
	fits_close_file(outfptr, &status);
	fail_if(status != 0);
}

/*
 * Helper: compress a floating point image with subtractive dithering and
 * read it back.  While such an image is being written, its ZDITHER0
 * keyword holds the seed request, which is zero or negative unless a
 * seed was given; the finished file must have a seed in the range
 * 1 to 10000.
 */
static void
check_float_dither_roundtrip(int method, int seed)
{
	fitsfile *fptr;
	int status = 0;
	float *original, *decompressed;
	int i, is_compressed, zdither0;

	original = malloc(64 * 64 * sizeof *original);
	decompressed = malloc(64 * 64 * sizeof *decompressed);
	fail_if(original == NULL || decompressed == NULL);

	compress_float_image(original, method, seed);

	/* The compressed image is in HDU 2 */
	fits_open_file(&fptr, test_path2, READONLY, &status);
	fail_if(status != 0);
	fits_movabs_hdu(fptr, 2, NULL, &status);
	fail_if(status != 0);

	is_compressed = fits_is_compressed_image(fptr, &status);
	fail_if(status != 0);
	fail_if(is_compressed != 1);

	fits_read_key(fptr, TINT, "ZDITHER0", &zdither0, NULL, &status);
	fail_if(status != 0);
	fail_if(zdither0 < 1 || zdither0 > 10000);
	if (seed > 0) {
		fail_if(zdither0 != seed);
	}

	fits_read_img(fptr, TFLOAT, 1, 64 * 64, NULL, decompressed, NULL,
		&status);
	fail_if(status != 0);

	/*
	 * The compression is lossy: the pixel values are quantized in
	 * steps of a fraction of the pixel to pixel scatter, which is
	 * well below 1 here.
	 */
	for (i = 0; i < 64 * 64; i += 1) {
		fail_if(fabs(decompressed[i] - original[i]) > 0.5);
	}

	fits_close_file(fptr, &status);
	fail_if(status != 0);

	free(original);
	free(decompressed);
}

/*
 * Test compression of floating point images with subtractive dithering
 * for each way of choosing the dithering seed
 */
static void
test_float_dither_seed_from_clock(void)
{
	check_float_dither_roundtrip(SUBTRACTIVE_DITHER_1, 0);
	check_float_dither_roundtrip(SUBTRACTIVE_DITHER_2, 0);
}

static void
test_float_dither_seed_from_checksum(void)
{
	check_float_dither_roundtrip(SUBTRACTIVE_DITHER_1, -1);
	check_float_dither_roundtrip(SUBTRACTIVE_DITHER_2, -1);
}

static void
test_float_dither_fixed_seed(void)
{
	check_float_dither_roundtrip(SUBTRACTIVE_DITHER_1, 1);
	check_float_dither_roundtrip(SUBTRACTIVE_DITHER_1, 10000);
	check_float_dither_roundtrip(SUBTRACTIVE_DITHER_2, 4321);
}

/*
 * Helper: overwrite the value of the ZDITHER0 card of a FITS file
 * without going through CFITSIO
 */
static void
overwrite_zdither0(const char *path, int value)
{
	FILE *f;
	char card[81];
	long pos = 0;
	int found = 0;

	f = fopen(path, "r+b");
	fail_if(f == NULL);

	while (fread(card, 1, 80, f) == 80) {
		if (strncmp(card, "ZDITHER0=", 9) == 0) {
			memset(card, ' ', 80);
			sprintf(card, "ZDITHER0= %20d", value);
			card[30] = ' ';  /* replace the terminating null */
			fail_if(fseek(f, pos, SEEK_SET) != 0);
			fail_if(fwrite(card, 1, 80, f) != 80);
			found = 1;
			break;
		}
		pos += 80;
	}

	fail_if(fclose(f) != 0);
	fail_if(!found);
}

/*
 * Test that a compressed floating point image with a ZDITHER0 value
 * that is not a valid dithering seed is not decompressed
 */
static void
test_float_dither_bad_seed(void)
{
	static const int bad_seed[] = { 0, -1, -12345, 10001 };
	fitsfile *fptr;
	int status;
	float *original, *decompressed;
	size_t k;

	original = malloc(64 * 64 * sizeof *original);
	decompressed = malloc(64 * 64 * sizeof *decompressed);
	fail_if(original == NULL || decompressed == NULL);

	for (k = 0; k < sizeof bad_seed / sizeof bad_seed[0]; k += 1) {
		compress_float_image(original, SUBTRACTIVE_DITHER_1, 1);
		overwrite_zdither0(test_path2, bad_seed[k]);

		status = 0;
		fits_open_file(&fptr, test_path2, READONLY, &status);
		fail_if(status != 0);

		/* either of these two calls has to report the error */
		fits_movabs_hdu(fptr, 2, NULL, &status);
		fits_read_img(fptr, TFLOAT, 1, 64 * 64, NULL, decompressed,
			NULL, &status);
		fail_if(status != DATA_DECOMPRESSION_ERR);

		status = 0;
		fits_clear_errmsg();
		fits_close_file(fptr, &status);
		fail_if(status != 0);
	}

	free(original);
	free(decompressed);
}

/*
 * Round trip of a binary table with complex columns through
 * fits_compress_table / fits_uncompress_table with GZIP_2 (issue #135).
 * The writer stores complex columns unshuffled, so the reader must not
 * reject them.
 */
static void
test_compress_table_gzip2_complex(void)
{
	fitsfile *infptr, *cfptr, *ufptr;
	int status = 0;
	const long nrows = 2000;
	char *ttype[] = { "C", "M", "E" };
	char *tform[] = { "1C", "2M", "1E" };
	char *tunit[] = { "", "", "" };
	float *c, *cout, *e, *eout;
	double *m, *mout;
	long ii;

	c = malloc(nrows * 2 * sizeof(float));
	cout = malloc(nrows * 2 * sizeof(float));
	m = malloc(nrows * 4 * sizeof(double));
	mout = malloc(nrows * 4 * sizeof(double));
	e = malloc(nrows * sizeof(float));
	eout = malloc(nrows * sizeof(float));
	fail_if(!c || !cout || !m || !mout || !e || !eout);

	for (ii = 0; ii < nrows; ii++) {
		c[2 * ii] = (float) ii * 0.5f;
		c[2 * ii + 1] = (float) (-ii) * 0.25f;
		m[4 * ii] = ii * 1.5;
		m[4 * ii + 1] = -ii * 2.5;
		m[4 * ii + 2] = ii * 1e-3;
		m[4 * ii + 3] = 1e10 - ii;
		e[ii] = (float) ii * 3.0f;
	}

	fits_create_file(&infptr, "!" test_path, &status);
	fits_create_tbl(infptr, BINARY_TBL, 0, 3, ttype, tform, tunit,
	                "DATA", &status);
	fits_write_col(infptr, TCOMPLEX, 1, 1, 1, nrows, c, &status);
	fits_write_col(infptr, TDBLCOMPLEX, 2, 1, 1, 2 * nrows, m, &status);
	fits_write_col(infptr, TFLOAT, 3, 1, 1, nrows, e, &status);
	fits_write_key(infptr, TSTRING, "FZALGOR", "GZIP_2", NULL, &status);
	fits_flush_file(infptr, &status);
	fail_if(status != 0);

	fits_create_file(&cfptr, "!" test_path2, &status);
	fits_create_img(cfptr, BYTE_IMG, 0, NULL, &status);
	fail_if(status != 0);
	fits_compress_table(infptr, cfptr, &status);
	fail_if(status != 0);
	fits_close_file(infptr, &status);

	fits_create_file(&ufptr, "mem://", &status);
	fits_create_img(ufptr, BYTE_IMG, 0, NULL, &status);
	fits_movabs_hdu(cfptr, 2, NULL, &status);
	fail_if(status != 0);
	fits_uncompress_table(cfptr, ufptr, &status);
	fail_if(status != 0);

	fits_read_col(ufptr, TCOMPLEX, 1, 1, 1, nrows, NULL, cout, NULL, &status);
	fits_read_col(ufptr, TDBLCOMPLEX, 2, 1, 1, 2 * nrows, NULL, mout, NULL,
	              &status);
	fits_read_col(ufptr, TFLOAT, 3, 1, 1, nrows, NULL, eout, NULL, &status);
	fail_if(status != 0);
	fail_if(memcmp(c, cout, nrows * 2 * sizeof(float)) != 0);
	fail_if(memcmp(m, mout, nrows * 4 * sizeof(double)) != 0);
	fail_if(memcmp(e, eout, nrows * sizeof(float)) != 0);

	fits_close_file(ufptr, &status);
	fits_close_file(cfptr, &status);
	fail_if(status != 0);

	free(c); free(cout); free(m); free(mout); free(e); free(eout);
}

int
main(void)
{
	test_compression_type();
	test_tile_dimensions();
	test_quantize_level();
	test_noise_bits();
	test_rice_compress_short();
	test_gzip_compress();
	test_plio_compress();
	test_hcompress_compress();
	test_is_compressed_uncompressed();
	test_compress_byte_image();
	test_dither_seed();
	test_float_dither_seed_from_clock();
	test_float_dither_seed_from_checksum();
	test_float_dither_fixed_seed();
	test_float_dither_bad_seed();
	test_compress_table_gzip2_complex();

	remove(test_path);
	remove(test_path2);

	return 0;
}
