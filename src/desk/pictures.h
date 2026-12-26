// PNG and JPEG from a file
static void jpeg_bad(j_common_ptr c) { longjmp(*(jmp_buf *)c->client_data, 1); }
static cairo_surface_t *picture(const char *path) {
	const char *e = strrchr(path, '.');
	if (!e || strcasecmp(e, ".png") == 0) return cairo_image_surface_create_from_png(path);
	FILE *f = fopen(path, "rb"); cairo_surface_t *volatile s = NULL; if (!f) return cairo_image_surface_create_from_png(path);
	struct jpeg_decompress_struct c; struct jpeg_error_mgr m; jmp_buf out; c.err = jpeg_std_error(&m); m.error_exit = jpeg_bad;
	jpeg_create_decompress(&c); c.client_data = &out;
	if (setjmp(out)) { jpeg_destroy_decompress(&c); fclose(f); if (s) cairo_surface_destroy(s); return cairo_image_surface_create(CAIRO_FORMAT_RGB24, 0, 0); }
	jpeg_stdio_src(&c, f); jpeg_read_header(&c, TRUE);
	// Huge photos are read at a half, a quarter or an eighth
	c.scale_num = 1; c.scale_denom = c.image_width > 10240 ? 4 : c.image_width > 5120 ? 2 : 1; c.out_color_space = JCS_EXT_BGRX; jpeg_start_decompress(&c);
	s = cairo_image_surface_create(CAIRO_FORMAT_RGB24, c.output_width, c.output_height); unsigned char *d_ = cairo_image_surface_get_data(s); int st = cairo_image_surface_get_stride(s);
	while (d_ && c.output_scanline < c.output_height) { JSAMPROW r = d_ + (size_t)c.output_scanline * st; jpeg_read_scanlines(&c, &r, 1); }
	jpeg_finish_decompress(&c); jpeg_destroy_decompress(&c); fclose(f); cairo_surface_mark_dirty(s); return s;
}
static bool is_picture(const char *n) { const char *e = strrchr(n, '.'); return n[0] != '.' && e && (!strcasecmp(e, ".png") || !strcasecmp(e, ".jpg") || !strcasecmp(e, ".jpeg")); }
