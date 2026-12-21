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
 * The first read converts the whole tile, including the blank pixel.
 * Later reads must use their own null handling even on the same tile.
 */
static void
test_tile_null_substitution(void)
{
	fitsfile *fptr;
	int status = 0, anynul = 0;
	long naxes[2] = { 4, 2 };
	long good[2] = { 1, 1 }, missing[2] = { 2, 1 };
	short blank = -32768;
	short data[8] = { 5, blank, 6, 7, 8, 9, 10, 11 };
	float nulval = -111, value = 0;
	char flag = 1;

	fits_create_file(&fptr, "!" test_path, &status);
	fail_if(status != 0);
	fits_set_compression_type(fptr, RICE_1, &status);
	fits_set_tile_dim(fptr, 2, naxes, &status);
	fits_create_img(fptr, SHORT_IMG, 2, naxes, &status);
	fail_if(status != 0);
	fits_update_key(fptr, TSHORT, "BLANK", &blank, NULL, &status);
	fits_write_img(fptr, TSHORT, 1, 8, data, &status);
	fits_close_file(fptr, &status);
	fail_if(status != 0);

	fits_open_image(&fptr, test_path, READONLY, &status);
	fail_if(status != 0);
	fail_if(!fits_is_compressed_image(fptr, &status) || status != 0);

	fits_read_pix(fptr, TFLOAT, good, 1, &nulval, &value, &anynul, &status);
	fail_if(status != 0 || value != 5);

	nulval = -222;
	fits_read_pix(fptr, TFLOAT, missing, 1, &nulval, &value, &anynul,
		&status);
	fail_if(status != 0 || !anynul || value != -222);

	/* Switch to flags, then read the blank from the cached tile. */
	fits_read_pixnull(fptr, TFLOAT, good, 1, &value, &flag, &anynul,
		&status);
	fail_if(status != 0 || flag || value != 5);
	fits_read_pixnull(fptr, TFLOAT, missing, 1, &value, &flag, &anynul,
		&status);
	fail_if(status != 0 || !anynul || !flag);

	/* Read the stored BLANK without substitution, then re-enable it. */
	fits_read_pix(fptr, TFLOAT, missing, 1, NULL, &value, &anynul, &status);
	fail_if(status != 0 || anynul || value != blank);
	fits_read_pix(fptr, TFLOAT, missing, 1, &nulval, &value, &anynul,
		&status);
	fail_if(status != 0 || !anynul || value != -222);

	fits_close_file(fptr, &status);
	fail_if(status != 0);
}

/* Copy a section after reading a valid pixel outside it in the same tile. */
static void
check_copy_after_read(float *nulval)
{
	fitsfile *infptr, *outfptr;
	int status = 0, anynul = 0;
	long naxes[2] = { 4, 2 }, first[2] = { 1, 1 };
	float missing = -404.0f, value, pixels[2];
	float data[8] = { 5, missing, 6, 7, 8, 9, 10, 11 };
	const float tolerance = 0.13f; /* Half a quantization step plus rounding. */
	char section[] = "2:3,1:1";

	fits_create_file(&infptr, "!" test_path, &status);
	fail_if(status != 0);
	fits_set_compression_type(infptr, RICE_1, &status);
	fits_set_tile_dim(infptr, 2, naxes, &status);
	fits_set_quantize_level(infptr, -0.25f, &status);
	fits_set_quantize_method(infptr, SUBTRACTIVE_DITHER_1, &status);
	fits_set_dither_seed(infptr, 1, &status);
	fits_create_img(infptr, FLOAT_IMG, 2, naxes, &status);
	fits_write_imgnull(infptr, TFLOAT, 1, 8, data, &missing, &status);
	fits_close_file(infptr, &status);
	fail_if(status != 0);

	fits_open_image(&infptr, test_path, READONLY, &status);
	fail_if(status != 0);
	fail_if(!fits_is_compressed_image(infptr, &status) || status != 0);
	fits_read_pix(infptr, TFLOAT, first, 1, nulval, &value, &anynul, &status);
	fail_if(status != 0 || !(fabsf(value - 5.0f) < tolerance));

	fits_create_file(&outfptr, "!" test_path2, &status);
	fail_if(status != 0);
	fits_copy_image_section(infptr, outfptr, section, &status);
	fits_close_file(outfptr, &status);
	fits_close_file(infptr, &status);
	fail_if(status != 0);

	fits_open_image(&outfptr, test_path2, READONLY, &status);
	fail_if(status != 0);
	fits_read_pix(outfptr, TFLOAT, first, 2, NULL, pixels, &anynul, &status);
	fail_if(status != 0 || !isnan(pixels[0]) ||
		!(fabsf(pixels[1] - 6.0f) < tolerance));
	fits_close_file(outfptr, &status);
	fail_if(status != 0);
}

static void
test_copy_section_preserves_undefined_pixels(void)
{
	float nulval = 12.5f;

	check_copy_after_read(&nulval);
	check_copy_after_read(NULL);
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

int
main(void)
{
	test_compression_type();
	test_tile_dimensions();
	test_quantize_level();
	test_noise_bits();
	test_rice_compress_short();
	test_tile_null_substitution();
	test_copy_section_preserves_undefined_pixels();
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

	remove(test_path);
	remove(test_path2);

	return 0;
}
