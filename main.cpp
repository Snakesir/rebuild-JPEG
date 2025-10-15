#define _CRT_SECURE_NO_WARNINGS
#include <cstdio>
#include <jpeglib.h>

static void copy_markers(j_decompress_ptr src, j_compress_ptr dst) {
    for (jpeg_saved_marker_ptr m = src->marker_list; m; m = m->next)
        jpeg_write_marker(dst, m->marker, m->data, m->data_length);
}

int main(int argc, char** argv) {
    const char* in_path = (argc >= 2) ? argv[1] : "pic1.jpg";
    const char* out_path = (argc >= 3) ? argv[2] : "pic_repacked1.jpg";

    FILE* fin = fopen(in_path, "rb");  if (!fin) { perror("in"); return 1; }
    FILE* fout = fopen(out_path, "wb"); if (!fout) { perror("out"); fclose(fin); return 1; }

    // ---- 解压端 ----
    jpeg_decompress_struct src; jpeg_error_mgr jerr1;
    src.err = jpeg_std_error(&jerr1);
    jpeg_create_decompress(&src);

    for (int m = 0xE0; m <= 0xEF; ++m) jpeg_save_markers(&src, m, 0xFFFF);
    jpeg_save_markers(&src, JPEG_COM, 0xFFFF);

    jpeg_stdio_src(&src, fin);
    jpeg_read_header(&src, TRUE);

    // 直接读“量化后系数”的虚拟数组（只读）
    jvirt_barray_ptr* src_coef_arrays = jpeg_read_coefficients(&src);

    // ---- 压缩端 ----
    jpeg_compress_struct dst; jpeg_error_mgr jerr2;
    dst.err = jpeg_std_error(&jerr2);
    jpeg_create_compress(&dst);
    jpeg_stdio_dest(&dst, fout);

    // 复制关键参数（尺寸、采样、DQT、DHT、DRI…）
    jpeg_copy_critical_parameters(&src, &dst);
    // 可选：dst.optimize_coding = TRUE; // 重新统计生成DHT（位流不同但可解码）

    // 关键：把“源的虚拟系数数组”直接交给目的压缩器
    jpeg_write_coefficients(&dst, src_coef_arrays);

    // 可选：复制 APP/EXIF/ICC/COM
    copy_markers(&src, &dst);

    // 完成 & 清理
    jpeg_finish_compress(&dst);
    jpeg_destroy_compress(&dst);

    jpeg_finish_decompress(&src);
    jpeg_destroy_decompress(&src);

    fclose(fin); fclose(fout);
    return 0;
}
