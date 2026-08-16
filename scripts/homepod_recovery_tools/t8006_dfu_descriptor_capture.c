/*
 * t8006_dfu_descriptor_capture.c
 * T8006_SECUREROM_DESCRIPTOR_CAPTURE_001
 *
 * ALLOWED: GET_DESCRIPTOR only (device / config / string)
 * FORBIDDEN: DFU_DNLOAD, ZLP/Finish, SET_INTERFACE, CLRSTATUS, ABORT,
 *            claim/set configuration, VDM, restore
 *
 * Usage:
 *   ./t8006_dfu_descriptor_capture <outdir>
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdint.h>
#include <sys/stat.h>
#include <errno.h>
#include <libusb-1.0/libusb.h>

#define APPLE_VID 0x05AC
#define DFU_PID   0x1227

#define USB_REQ_GET_DESCRIPTOR 0x06
#define USB_DT_DEVICE          0x01
#define USB_DT_CONFIG          0x02
#define USB_DT_STRING          0x03

static int write_bin(const char *path, const unsigned char *buf, int len)
{
	FILE *f = fopen(path, "wb");
	if (!f)
		return -1;
	if ((int)fwrite(buf, 1, (size_t)len, f) != len) {
		fclose(f);
		return -1;
	}
	fclose(f);
	return 0;
}

static void append_hex(FILE *f, const char *label, const unsigned char *buf, int len)
{
	fprintf(f, "## %s (%d bytes)\n\n```\n", label, len);
	for (int i = 0; i < len; i++) {
		fprintf(f, "%02x%s", buf[i], ((i + 1) % 16 == 0 || i + 1 == len) ? "\n" : " ");
	}
	fprintf(f, "```\n\n");
}

/* Standard device-to-host GET_DESCRIPTOR; no claim, no set_interface. */
static int get_descriptor(libusb_device_handle *h, uint8_t type, uint8_t index,
			  uint16_t langid, unsigned char *buf, int buflen, int timeout_ms)
{
	return libusb_control_transfer(
		h,
		LIBUSB_ENDPOINT_IN | LIBUSB_REQUEST_TYPE_STANDARD | LIBUSB_RECIPIENT_DEVICE,
		USB_REQ_GET_DESCRIPTOR,
		(uint16_t)((type << 8) | index),
		langid,
		buf,
		(uint16_t)buflen,
		timeout_ms);
}

static int utf16le_to_ascii(const unsigned char *desc, int len, char *out, int outlen)
{
	if (len < 2 || desc[1] != USB_DT_STRING)
		return -1;
	int di = 0;
	for (int si = 2; si + 1 < len && si < desc[0] && di < outlen - 1; si += 2) {
		if (desc[si + 1] == 0)
			out[di++] = (char)desc[si];
		else
			out[di++] = '?';
	}
	out[di] = '\0';
	return di;
}

int main(int argc, char **argv)
{
	const char *outdir = (argc >= 2) ? argv[1] : ".";
	char path[1024];
	int rc;

	if (mkdir(outdir, 0755) != 0 && errno != EEXIST) {
		fprintf(stderr, "mkdir %s: %s\n", outdir, strerror(errno));
		return 2;
	}

	libusb_context *ctx = NULL;
	rc = libusb_init(&ctx);
	if (rc) {
		fprintf(stderr, "libusb_init: %s\n", libusb_strerror(rc));
		return 2;
	}

	libusb_device_handle *h = libusb_open_device_with_vid_pid(ctx, APPLE_VID, DFU_PID);
	if (!h) {
		fprintf(stderr, "NO_DEVICE: no 05AC:1227 present (SecureROM DFU required)\n");
		libusb_exit(ctx);
		return 1;
	}

	/* Explicitly do NOT: set_configuration, claim_interface, set_interface,
	 * or any DFU class requests. */

	unsigned char raw[4096];
	int raw_len = 0;
	FILE *hexf = NULL;
	snprintf(path, sizeof(path), "%s/descriptors_hex.md", outdir);
	hexf = fopen(path, "w");
	if (!hexf) {
		fprintf(stderr, "open hex md failed\n");
		libusb_close(h);
		libusb_exit(ctx);
		return 2;
	}
	fprintf(hexf, "# Raw GET_DESCRIPTOR hex dumps\n\n");
	fprintf(hexf, "Policy: Standard GET_DESCRIPTOR only. No SET_INTERFACE/DNLOAD/class reqs.\n\n");

	/* --- Device descriptor (bus GET_DESCRIPTOR) --- */
	unsigned char dev[18];
	memset(dev, 0, sizeof(dev));
	rc = get_descriptor(h, USB_DT_DEVICE, 0, 0, dev, (int)sizeof(dev), 2000);
	if (rc < 0) {
		fprintf(stderr, "GET_DESCRIPTOR device failed: %s\n", libusb_strerror(rc));
		fclose(hexf);
		libusb_close(h);
		libusb_exit(ctx);
		return 3;
	}
	int dev_len = rc;
	snprintf(path, sizeof(path), "%s/device_descriptor.bin", outdir);
	write_bin(path, dev, dev_len);
	append_hex(hexf, "Device descriptor", dev, dev_len);
	memcpy(raw + raw_len, dev, (size_t)dev_len);
	raw_len += dev_len;

	uint8_t iManufacturer = (dev_len >= 15) ? dev[14] : 0;
	uint8_t iProduct = (dev_len >= 16) ? dev[15] : 0;
	uint8_t iSerial = (dev_len >= 17) ? dev[16] : 0;
	uint8_t bNumConfigurations = (dev_len >= 18) ? dev[17] : 0;

	/* --- String langid table (index 0) --- */
	unsigned char lang[64];
	memset(lang, 0, sizeof(lang));
	uint16_t langid = 0x0409;
	rc = get_descriptor(h, USB_DT_STRING, 0, 0, lang, (int)sizeof(lang), 2000);
	if (rc >= 4 && lang[1] == USB_DT_STRING) {
		snprintf(path, sizeof(path), "%s/string_index0_langids.bin", outdir);
		write_bin(path, lang, rc);
		append_hex(hexf, "String index 0 (langids)", lang, rc);
		langid = (uint16_t)(lang[2] | (lang[3] << 8));
		memcpy(raw + raw_len, lang, (size_t)rc);
		raw_len += rc;
	} else {
		fprintf(stderr, "WARN: string langid table failed (%d); using 0x0409\n", rc);
	}

	/* --- Config descriptor(s): first read 9 bytes for wTotalLength --- */
	for (uint8_t cfg = 0; cfg < bNumConfigurations && cfg < 4; cfg++) {
		unsigned char cfghdr[9];
		memset(cfghdr, 0, sizeof(cfghdr));
		rc = get_descriptor(h, USB_DT_CONFIG, cfg, 0, cfghdr, 9, 2000);
		if (rc < 9) {
			fprintf(stderr, "GET_DESCRIPTOR config %u hdr failed: %d\n", cfg, rc);
			continue;
		}
		uint16_t wTotal = (uint16_t)(cfghdr[2] | (cfghdr[3] << 8));
		if (wTotal < 9 || wTotal > 1024)
			wTotal = 9;
		unsigned char *cfgbuf = calloc(1, wTotal);
		if (!cfgbuf)
			break;
		rc = get_descriptor(h, USB_DT_CONFIG, cfg, 0, cfgbuf, wTotal, 2000);
		if (rc < 0) {
			fprintf(stderr, "GET_DESCRIPTOR config %u full failed: %s\n", cfg,
				libusb_strerror(rc));
			free(cfgbuf);
			continue;
		}
		snprintf(path, sizeof(path), "%s/config_descriptor_%u.bin", outdir, cfg);
		write_bin(path, cfgbuf, rc);
		snprintf(path, sizeof(path), "Configuration descriptor index %u", cfg);
		append_hex(hexf, path, cfgbuf, rc);
		if (raw_len + rc < (int)sizeof(raw)) {
			memcpy(raw + raw_len, cfgbuf, (size_t)rc);
			raw_len += rc;
		}
		free(cfgbuf);
	}

	/* --- String descriptors: manufacturer, product, serial --- */
	struct {
		uint8_t idx;
		const char *name;
	} strs[] = {
		{ iManufacturer, "manufacturer" },
		{ iProduct, "product" },
		{ iSerial, "serial" },
	};
	for (size_t i = 0; i < sizeof(strs) / sizeof(strs[0]); i++) {
		if (strs[i].idx == 0)
			continue;
		unsigned char sbuf[512];
		memset(sbuf, 0, sizeof(sbuf));
		/* length probe */
		rc = get_descriptor(h, USB_DT_STRING, strs[i].idx, langid, sbuf, 2, 2000);
		if (rc < 2 || sbuf[1] != USB_DT_STRING)
			continue;
		int need = sbuf[0];
		if (need < 2 || need > (int)sizeof(sbuf))
			need = 2;
		rc = get_descriptor(h, USB_DT_STRING, strs[i].idx, langid, sbuf, need, 2000);
		if (rc < 2)
			continue;
		snprintf(path, sizeof(path), "%s/string_%s.bin", outdir, strs[i].name);
		write_bin(path, sbuf, rc);
		snprintf(path, sizeof(path), "String '%s' (index %u)", strs[i].name, strs[i].idx);
		append_hex(hexf, path, sbuf, rc);
		char ascii[256];
		if (utf16le_to_ascii(sbuf, rc, ascii, (int)sizeof(ascii)) >= 0) {
			snprintf(path, sizeof(path), "%s/string_%s.txt", outdir, strs[i].name);
			FILE *tf = fopen(path, "w");
			if (tf) {
				fprintf(tf, "%s\n", ascii);
				fclose(tf);
			}
			fprintf(hexf, "ASCII: `%s`\n\n", ascii);
		}
		if (raw_len + rc < (int)sizeof(raw)) {
			memcpy(raw + raw_len, sbuf, (size_t)rc);
			raw_len += rc;
		}
	}

	snprintf(path, sizeof(path), "%s/raw_descriptors.bin", outdir);
	write_bin(path, raw, raw_len);
	fclose(hexf);

	/* meta */
	snprintf(path, sizeof(path), "%s/capture_meta.txt", outdir);
	FILE *mf = fopen(path, "w");
	if (mf) {
		fprintf(mf, "vid=0x%04x\n", APPLE_VID);
		fprintf(mf, "pid=0x%04x\n", DFU_PID);
		fprintf(mf, "method=libusb_control_transfer GET_DESCRIPTOR only\n");
		fprintf(mf, "set_interface=NO\n");
		fprintf(mf, "set_configuration=NO\n");
		fprintf(mf, "claim_interface=NO\n");
		fprintf(mf, "dfu_class_requests=NO\n");
		fprintf(mf, "device_descriptor_len=%d\n", dev_len);
		fprintf(mf, "iManufacturer=%u\n", iManufacturer);
		fprintf(mf, "iProduct=%u\n", iProduct);
		fprintf(mf, "iSerialNumber=%u\n", iSerial);
		fprintf(mf, "bNumConfigurations=%u\n", bNumConfigurations);
		fprintf(mf, "langid=0x%04x\n", langid);
		fprintf(mf, "raw_descriptors_len=%d\n", raw_len);
		fclose(mf);
	}

	printf("OK captured raw_descriptors.bin (%d bytes) into %s\n", raw_len, outdir);
	libusb_close(h);
	libusb_exit(ctx);
	return 0;
}
