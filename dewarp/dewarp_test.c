/*
 * Copyright (c) 2014 Amlogic, Inc. All rights reserved.
 *
 * This source code is subject to the terms and conditions defined in the
 * file 'LICENSE' which is part of this source code package.
 *
 * Description:
 */

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/mman.h>
#include <unistd.h>
#include <sys/types.h>
#include <sys/stat.h>
#include <fcntl.h>
#include <sys/time.h>
#include <gdc_api.h>
#include <IONmem.h>
#include <dma-buf.h>
#include <dma-heap.h>
#include "dewarp_api.h"

static int mem_type;
static int firmware_circle = 1;
static int hardware_circle = 1;
char in_file[256] = {0};
char in2_file[256] = {0};
int use_input2;
char in3_file[256] = {0};
int use_input3;
char in4_file[256] = {0};
int use_input4;
char out_file[256];
char dump_fw_file[256];
char static_fw_file[256];

char meshin_file[WIN_MAX][256];
float *meshin_data_table[WIN_MAX];

static inline unsigned long myclock()
{
	struct timeval tv;

	gettimeofday (&tv, NULL);

	return (tv.tv_sec * 1000 + tv.tv_usec / 1000);
}

static void print_usage(void)
{
	printf ("Usage: dewarp_test [options]\n\n");
	printf ("Options:\n\n");
	printf ("  -help                                                                                                                                                   \n");
	printf ("  -win_num <Num>                                                                                                                                          \n");
	printf ("  -tile_x_step <Num>                                                                                                                                      \n");
	printf ("  -tile_y_step <Num>                                                                                                                                      \n");
	printf ("  -input_size <WxH>                                                                                                                                       \n");
	printf ("  -input_offset <X_Y>                                                                                                                                     \n");
	printf ("  -fov <Num>                                                                                                                                              \n");
	printf ("  -radius <Num>                                                                                                                                           \n");
	printf ("  -fisheye <0:normal lens 1:fisheye lens>                                                                                                                 \n");
	printf ("  -color_mode <0:YUV420_PLANAR 1:YUV420_SEMIPLANAR 2:YONLY>                                                                                               \n");
	printf ("  -output_size <WxH>                                                                                                                                      \n");
	printf ("  -proj1 <ProjMode_Pan_Tilt_Rotation_Zoom_StrengthH_StrengthV_Mirror_ShearX_ShearY_Pitch_Yaw_Roll_Fov_CorrectMode_K0_K1_K2_K3_CorrectStrEn_CorrectStr>    \n");
	printf ("  -proj2 <ProjMode_Pan_Tilt_Rotation_Zoom_StrengthH_StrengthV_Mirror_ShearX_ShearY_Pitch_Yaw_Roll_Fov_CorrectMode_K0_K1_K2_K3_CorrectStrEn_CorrectStr>    \n");
	printf ("  -proj3 <ProjMode_Pan_Tilt_Rotation_Zoom_StrengthH_StrengthV_Mirror_ShearX_ShearY_Pitch_Yaw_Roll_Fov_CorrectMode_K0_K1_K2_K3_CorrectStrEn_CorrectStr>    \n");
	printf ("  -proj4 <ProjMode_Pan_Tilt_Rotation_Zoom_StrengthH_StrengthV_Mirror_ShearX_ShearY_Pitch_Yaw_Roll_Fov_CorrectMode_K0_K1_K2_K3_CorrectStrEn_CorrectStr>    \n");
	printf ("  -clb1 <Fx_Fy_Cx_Cy_K1_K2_K3_P1_P2_K4_K5_K6>                                                                                                             \n");
	printf ("  -clb2 <Fx_Fy_Cx_Cy_K1_K2_K3_P1_P2_K4_K5_K6>                                                                                                             \n");
	printf ("  -clb3 <Fx_Fy_Cx_Cy_K1_K2_K3_P1_P2_K4_K5_K6>                                                                                                             \n");
	printf ("  -clb4 <Fx_Fy_Cx_Cy_K1_K2_K3_P1_P2_K4_K5_K6>                                                                                                             \n");
	printf ("  -meshin1 <Xstart_Ystart_Xlen_Ylen_Xstep_Ystep>                                                                                                          \n");
	printf ("  -meshin2 <Xstart_Ystart_Xlen_Ylen_Xstep_Ystep>                                                                                                          \n");
	printf ("  -meshin3 <Xstart_Ystart_Xlen_Ylen_Xstep_Ystep>                                                                                                          \n");
	printf ("  -meshin4 <Xstart_Ystart_Xlen_Ylen_Xstep_Ystep>                                                                                                          \n");
	printf ("  -meshin1_file <MeshinDataFileName>                                                                                                                      \n");
	printf ("  -meshin2_file <MeshinDataFileName>                                                                                                                      \n");
	printf ("  -meshin3_file <MeshinDataFileName>                                                                                                                      \n");
	printf ("  -meshin4_file <MeshinDataFileName>                                                                                                                      \n");
	printf ("  -dptz_param SrcU_SrcV_OutWW_OutHH_SrbUW_SrbVW_SrbWW_SrbHH_ScWW_ScHH_ZoomP_ZoomQ_PixelAspectRatioX_PixelAspectRatioY_Fx_Fy_UC_VC_K1_K2_K3_K4_K5_K6_P1_P2 \n");
	printf ("  -proc_param IntrpMode_Replace0_Replace1_Replace2_Edge0_Edge1_Edge2                                                                                      \n");
	printf ("  -win1 <WinStartX_WinEndX_WinStartY_WinEndY_ImgStartX_ImgEndX_ImgStartY_ImgEndY_MeshXLen_MeshYLen_CropEn_CropXStart_CropYStart>                          \n");
	printf ("  -win2 <WinStartX_WinEndX_WinStartY_WinEndY_ImgStartX_ImgEndX_ImgStartY_ImgEndY_MeshXLen_MeshYLen_CropEn_CropXStart_CropYStart>                          \n");
	printf ("  -win3 <WinStartX_WinEndX_WinStartY_WinEndY_ImgStartX_ImgEndX_ImgStartY_ImgEndY_MeshXLen_MeshYLen_CropEn_CropXStart_CropYStart>                          \n");
	printf ("  -win4 <WinStartX_WinEndX_WinStartY_WinEndY_ImgStartX_ImgEndX_ImgStartY_ImgEndY_MeshXLen_MeshYLen_CropEn_CropXStart_CropYStart>                          \n");
	printf ("  -prm_mode <0:use proj_param, 1:use clb_param 2:use meshin 3:use dptz_param>                                                                             \n");
	printf ("  -eis_matrix <Param1_Param2_Param3_Param4_Param5_Param6_Param7_Param8_Param9>                                                                            \n");
	printf ("  -circle <Num, set the same number of firmware calculation and hardware processing>                                                                      \n");
	printf ("  -firmware_circle <Num, the number of firmware calculation>                                                                                              \n");
	printf ("  -hardware_circle <Num, the number of hardware processing>                                                                                               \n");
	printf ("  -in_file  <ImageName>                                                                                                                                   \n");
	printf ("  -in2_file  <ImageName>                                                                                                                                  \n");
	printf ("  -in3_file  <ImageName>                                                                                                                                  \n");
	printf ("  -in4_file  <ImageName>                                                                                                                                  \n");
	printf ("  -out_file <ImageName>                                                                                                                                   \n");
	printf ("  -static_fw_file <FirmwareName>                                                                                                                          \n");
	printf ("  -mem_type <0:ion 1:gdc_dmabuf 2:generic dma buf, /dev/dma_heap/xxx>                                                                                     \n");
	printf ("  -dump_fw_file <FirmwareName>                                                                                                                            \n");
	printf ("\n");
}

static int parse_command_line(int argc, char *argv[], struct dewarp_params *dewarp_params)
{
	int i, param_cnt = 0, process_circle = 0;
	struct input_param *in      = &dewarp_params->input_param;
	struct output_param *out    = &dewarp_params->output_param;
	struct proj_param *proj     = &dewarp_params->proj_param[0];
	struct win_param *win       = &dewarp_params->win_param[0];
	struct clb_param *clb       = &dewarp_params->clb_param[0];
	struct meshin_param *meshin = &dewarp_params->meshin_param[0];
	struct dptz_param * dptz_param = &dewarp_params->dptz_param;
	struct proc_param *proc_param = &dewarp_params->proc_param;
	struct pano_param *pano_param = &dewarp_params->pano_param;

	dewarp_params->tile_x_step = 8; /* default x step */
	dewarp_params->tile_y_step = 8; /* default y step */
	/* parse command line */
	for (i = 1; i < argc; i++) {
		if (strncmp (argv[i], "-", 1) == 0) {
			if (strcmp (argv[i] + 1, "help") == 0) {
				print_usage();
				return -1;
			} else if (strcmp (argv[i] + 1, "win_num") == 0 && ++i < argc &&
				sscanf (argv[i], "%d", &dewarp_params->win_num) == 1) {
				param_cnt++;
				continue;
			} else if (strcmp (argv[i] + 1, "input_size") == 0 && ++i < argc &&
				sscanf (argv[i], "%dx%d", &in->width, &in->height) == 2) {
				param_cnt++;
				continue;
			} else if (strcmp (argv[i] + 1, "input_offset") == 0 && ++i < argc &&
				sscanf (argv[i], "%d_%d", &in->offset_x, &in->offset_y) == 2) {
				param_cnt++;
				continue;
			} else if (strcmp (argv[i] + 1, "fov") == 0 && ++i < argc &&
				sscanf (argv[i], "%d", &in->fov) == 1) {
				param_cnt++;
				continue;
			} else if (strcmp (argv[i] + 1, "radius") == 0 && ++i < argc &&
				sscanf (argv[i], "%f", &in->radius) == 1) {
				param_cnt++;
			} else if (strcmp (argv[i] + 1, "fisheye") == 0 && ++i < argc &&
				sscanf (argv[i], "%d", &in->fisheye) == 1) {
				param_cnt++;
			} else if (strcmp (argv[i] + 1, "color_mode") == 0 && ++i < argc &&
				sscanf (argv[i], "%x", &dewarp_params->color_mode) == 1) {
				param_cnt++;
				continue;
			} else if (strcmp (argv[i] + 1, "input_num") == 0 && ++i < argc &&
				sscanf (argv[i], "%d", &in->input_num) == 4) {
				param_cnt++;
				continue;
			} else if (strcmp (argv[i] + 1, "pano_en") == 0 && ++i < argc &&
				sscanf (argv[i], "%d", &in->pano_en) == 4) {
				param_cnt++;
				continue;
			} else if (strcmp (argv[i] + 1, "output_size") == 0 && ++i < argc &&
				sscanf (argv[i], "%dx%d", &out->width, &out->height) == 2) {
				param_cnt++;
				continue;
			} else if (strcmp (argv[i] + 1, "proj1") == 0 && ++i < argc &&
				sscanf (argv[i], "%d_%d_%d_%d_%f_%f_%f_%d_%lf_%lf_%d_%d_%d_%d_%d_%lf_%lf_%lf_%lf_%d_%f", &proj[0].projection_mode, &proj[0].pan, &proj[0].tilt,
				&proj[0].rotation, &proj[0].zoom, &proj[0].strength_hor, &proj[0].strength_ver, &proj[0].mirror,
				&proj[0].shx, &proj[0].shy, &proj[0].pitch, &proj[0].yaw, &proj[0].roll,
				&proj[0].fov, &proj[0].correct_mode, &proj[0].k[0], &proj[0].k[1], &proj[0].k[2], &proj[0].k[3],
				&proj[0].correct_str_en, &proj[0].correct_str) >= 7) {
				param_cnt++;
			} else if (strcmp (argv[i] + 1, "proj2") == 0 && ++i < argc &&
				sscanf (argv[i], "%d_%d_%d_%d_%f_%f_%f_%d_%lf_%lf_%d_%d_%d_%d_%d_%lf_%lf_%lf_%lf_%d_%f", &proj[1].projection_mode, &proj[1].pan, &proj[1].tilt,
				&proj[1].rotation, &proj[1].zoom, &proj[1].strength_hor, &proj[1].strength_ver, &proj[1].mirror,
				&proj[1].shx, &proj[1].shy, &proj[1].pitch, &proj[1].yaw, &proj[1].roll,
				&proj[1].fov, &proj[1].correct_mode, &proj[1].k[0], &proj[1].k[1], &proj[1].k[2], &proj[1].k[3],
				&proj[1].correct_str_en, &proj[1].correct_str) >= 7) {
				param_cnt++;
			} else if (strcmp (argv[i] + 1, "proj3") == 0 && ++i < argc &&
				sscanf (argv[i], "%d_%d_%d_%d_%f_%f_%f_%d_%lf_%lf_%d_%d_%d_%d_%d_%lf_%lf_%lf_%lf_%d_%f", &proj[2].projection_mode, &proj[2].pan, &proj[2].tilt,
				&proj[2].rotation, &proj[2].zoom, &proj[2].strength_hor, &proj[2].strength_ver, &proj[2].mirror,
				&proj[2].shx, &proj[2].shy, &proj[2].pitch, &proj[2].yaw, &proj[2].roll,
				&proj[2].fov, &proj[2].correct_mode, &proj[2].k[0], &proj[2].k[1], &proj[2].k[2], &proj[2].k[3],
				&proj[2].correct_str_en, &proj[2].correct_str) >= 7) {
				param_cnt++;
			} else if (strcmp (argv[i] + 1, "proj4") == 0 && ++i < argc &&
				sscanf (argv[i], "%d_%d_%d_%d_%f_%f_%f_%d_%lf_%lf_%d_%d_%d_%d_%d_%lf_%lf_%lf_%lf_%d_%f", &proj[3].projection_mode, &proj[3].pan, &proj[3].tilt,
				&proj[3].rotation, &proj[3].zoom, &proj[3].strength_hor, &proj[3].strength_ver, &proj[3].mirror,
				&proj[3].shx, &proj[3].shy, &proj[3].pitch, &proj[3].yaw, &proj[3].roll,
				&proj[3].fov, &proj[3].correct_mode, &proj[3].k[0], &proj[3].k[1], &proj[3].k[2], &proj[3].k[3],
				&proj[3].correct_str_en, &proj[3].correct_str) >= 7) {
				param_cnt++;
				continue;
			} else if (strcmp (argv[i] + 1, "clb1") == 0 && ++i < argc &&
				sscanf (argv[i], "%lf_%lf_%lf_%lf_%lf_%lf_%lf_%lf_%lf_%lf_%lf_%lf", &clb[0].fx, &clb[0].fy, &clb[0].cx, &clb[0].cy,
				&clb[0].k1, &clb[0].k2, &clb[0].k3, &clb[0].p1, &clb[0].p2, &clb[0].k4, &clb[0].k5, &clb[0].k6) == 12) {
				param_cnt++;
				continue;
			} else if (strcmp (argv[i] + 1, "clb2") == 0 && ++i < argc &&
				sscanf (argv[i], "%lf_%lf_%lf_%lf_%lf_%lf_%lf_%lf_%lf_%lf_%lf_%lf", &clb[1].fx, &clb[1].fy, &clb[1].cx, &clb[1].cy,
				&clb[1].k1, &clb[1].k2, &clb[1].k3, &clb[1].p1, &clb[1].p2, &clb[1].k4, &clb[1].k5, &clb[1].k6) == 12) {
				param_cnt++;
				continue;
			} else if (strcmp (argv[i] + 1, "clb3") == 0 && ++i < argc &&
				sscanf (argv[i], "%lf_%lf_%lf_%lf_%lf_%lf_%lf_%lf_%lf_%lf_%lf_%lf", &clb[2].fx, &clb[2].fy, &clb[2].cx, &clb[2].cy,
				&clb[2].k1, &clb[2].k2, &clb[2].k3, &clb[2].p1, &clb[2].p2, &clb[2].k4, &clb[2].k5, &clb[2].k6) == 12) {
				param_cnt++;
				continue;
			} else if (strcmp (argv[i] + 1, "clb4") == 0 && ++i < argc &&
				sscanf (argv[i], "%lf_%lf_%lf_%lf_%lf_%lf_%lf_%lf_%lf_%lf_%lf_%lf", &clb[3].fx, &clb[3].fy, &clb[3].cx, &clb[3].cy,
				&clb[3].k1, &clb[3].k2, &clb[3].k3, &clb[3].p1, &clb[3].p2, &clb[3].k4, &clb[3].k5, &clb[3].k6) == 12) {
				param_cnt++;
				continue;
			} else if (strcmp (argv[i] + 1, "meshin1") == 0 && ++i < argc &&
				sscanf (argv[i], "%d_%d_%d_%d_%d_%d", &meshin[0].x_start, &meshin[0].y_start, &meshin[0].x_len, &meshin[0].y_len,
					&meshin[0].x_step, &meshin[0].y_step) == 6) {
				param_cnt++;
				continue;
			} else if (strcmp (argv[i] + 1, "meshin2") == 0 && ++i < argc &&
				sscanf (argv[i], "%d_%d_%d_%d_%d_%d", &meshin[1].x_start, &meshin[1].y_start, &meshin[1].x_len, &meshin[1].y_len,
					&meshin[1].x_step, &meshin[1].y_step) == 6) {
				param_cnt++;
				continue;
			} else if (strcmp (argv[i] + 1, "meshin3") == 0 && ++i < argc &&
				sscanf (argv[i], "%d_%d_%d_%d_%d_%d", &meshin[2].x_start, &meshin[2].y_start, &meshin[2].x_len, &meshin[2].y_len,
					&meshin[2].x_step, &meshin[2].y_step) == 6) {
				param_cnt++;
				continue;
			} else if (strcmp (argv[i] + 1, "meshin4") == 0 && ++i < argc &&
				sscanf (argv[i], "%d_%d_%d_%d_%d_%d", &meshin[3].x_start, &meshin[3].y_start, &meshin[3].x_len, &meshin[3].y_len,
					&meshin[3].x_step, &meshin[3].y_step) == 6) {
				param_cnt++;
				continue;
			} else if (strcmp (argv[i] + 1, "meshin1_file") == 0 && ++i < argc &&
				sscanf (argv[i], "%s", meshin_file[0]) == 1) {
				param_cnt++;
				continue;
			} else if (strcmp (argv[i] + 1, "meshin2_file") == 0 && ++i < argc &&
				sscanf (argv[i], "%s", meshin_file[1]) == 1) {
				param_cnt++;
				continue;
			} else if (strcmp (argv[i] + 1, "meshin3_file") == 0 && ++i < argc &&
				sscanf (argv[i], "%s", meshin_file[2]) == 1) {
				param_cnt++;
				continue;
			} else if (strcmp (argv[i] + 1, "meshin4_file") == 0 && ++i < argc &&
				sscanf (argv[i], "%s", meshin_file[3]) == 1) {
				param_cnt++;
				continue;
			} else if (strcmp (argv[i] + 1, "dptz_param") == 0 && ++i < argc &&
				sscanf (argv[i], "%d_%d_%d_%d_%d_%d_%d_%d_%d_%d_%f_%f_%f_%f_%f_%f_%f_%f_%f_%f_%f_%f_%f_%f_%f_%f",
					&dptz_param->src_u,  &dptz_param->src_v, &dptz_param->out_ww, &dptz_param->out_hh,
					&dptz_param->srB_uW, &dptz_param->srB_vW,&dptz_param->srB_ww, &dptz_param->srB_hh,
					&dptz_param->sc_ww,  &dptz_param->sc_hh, &dptz_param->zoom_p, &dptz_param->zoom_q,
					&dptz_param->pixel_aspect_ratio_x, &dptz_param->pixel_aspect_ratio_y,
					&dptz_param->fx,&dptz_param->fy, &dptz_param->uC,&dptz_param->vC,
					&dptz_param->k1,&dptz_param->k2,&dptz_param->k3,&dptz_param->k4,
					&dptz_param->k5,&dptz_param->k6,&dptz_param->p1,&dptz_param->p2) == 26) {
				param_cnt++;
				continue;
			} else if (strcmp (argv[i] + 1, "proc_param") == 0 && ++i < argc &&
				sscanf (argv[i], "%d_%d_%d_%d_%d_%d_%d",
					&proc_param->intrp_mode, &proc_param->replace_0, &proc_param->replace_1, &proc_param->replace_2,
					&proc_param->edge_0, &proc_param->edge_1, &proc_param->edge_2) == 7) {
				param_cnt++;
				continue;
			} else if (strcmp (argv[i] + 1, "win1") == 0 && ++i < argc &&
				sscanf (argv[i], "%d_%d_%d_%d_%d_%d_%d_%d_%d_%d_%d_%d_%d", &win[0].win_start_x, &win[0].win_end_x, &win[0].win_start_y, &win[0].win_end_y,
					&win[0].img_start_x, &win[0].img_end_x, &win[0].img_start_y, &win[0].img_end_y, &win[0].mesh_x_len, &win[0].mesh_y_len,
					&win[0].crop_en, &win[0].crop_x_start, &win[0].crop_y_start) >= 8) {
				param_cnt++;
				continue;
			} else if (strcmp (argv[i] + 1, "win2") == 0 && ++i < argc &&
				sscanf (argv[i], "%d_%d_%d_%d_%d_%d_%d_%d_%d_%d_%d_%d_%d", &win[1].win_start_x, &win[1].win_end_x, &win[1].win_start_y, &win[1].win_end_y,
					&win[1].img_start_x, &win[1].img_end_x, &win[1].img_start_y, &win[1].img_end_y, &win[1].mesh_x_len, &win[1].mesh_y_len,
					&win[1].crop_en, &win[1].crop_x_start, &win[1].crop_y_start) >= 8) {
				param_cnt++;
				continue;
			} else if (strcmp (argv[i] + 1, "win3") == 0 && ++i < argc &&
				sscanf (argv[i], "%d_%d_%d_%d_%d_%d_%d_%d_%d_%d_%d_%d_%d", &win[2].win_start_x, &win[2].win_end_x, &win[2].win_start_y, &win[2].win_end_y,
					&win[2].img_start_x, &win[2].img_end_x, &win[2].img_start_y, &win[2].img_end_y, &win[2].mesh_x_len, &win[2].mesh_y_len,
					&win[2].crop_en, &win[2].crop_x_start, &win[2].crop_y_start) >= 8) {
				param_cnt++;
				continue;
			} else if (strcmp (argv[i] + 1, "win4") == 0 && ++i < argc &&
				sscanf (argv[i], "%d_%d_%d_%d_%d_%d_%d_%d_%d_%d_%d_%d_%d", &win[3].win_start_x, &win[3].win_end_x, &win[3].win_start_y, &win[3].win_end_y,
					&win[3].img_start_x, &win[3].img_end_x, &win[3].img_start_y, &win[3].img_end_y, &win[3].mesh_x_len, &win[3].mesh_y_len,
					&win[3].crop_en, &win[3].crop_x_start, &win[3].crop_y_start) >= 8) {
				param_cnt++;
				continue;
			} else if (strcmp (argv[i] + 1, "prm_mode") == 0 && ++i < argc &&
				sscanf (argv[i], "%d", &dewarp_params->prm_mode) == 1) {
				param_cnt++;
				continue;
			#if 0
			} else if (strcmp (argv[i] + 1, "eis_matrix") == 0 && ++i < argc) {
				float *eis_matrix = dewarp_params->eis_correct_matrix;

				if (sscanf (argv[i], "%f_%f_%f_%f_%f_%f_%f_%f_%f",
				&eis_matrix[0], &eis_matrix[1], &eis_matrix[2],
				&eis_matrix[3], &eis_matrix[4], &eis_matrix[5],
				&eis_matrix[6], &eis_matrix[7], &eis_matrix[8]) == 9)
				param_cnt++;
			#endif
			} else if (strcmp (argv[i] + 1, "tile_x_step") == 0 && ++i < argc &&
				sscanf (argv[i], "%d", &dewarp_params->tile_x_step) == 1) {
				param_cnt++;
				continue;
			} else if (strcmp (argv[i] + 1, "tile_y_step") == 0 && ++i < argc &&
				sscanf (argv[i], "%d", &dewarp_params->tile_y_step) == 1) {
				param_cnt++;
				continue;
			} else if (strcmp (argv[i] + 1, "circle") == 0 && ++i < argc &&
				sscanf (argv[i], "%d", &process_circle) == 1) {
				firmware_circle = process_circle;
				hardware_circle = process_circle;
				param_cnt++;
				continue;
			} else if (strcmp (argv[i] + 1, "firmware_circle") == 0 && ++i < argc &&
				sscanf (argv[i], "%d", &firmware_circle) == 1) {
				param_cnt++;
				continue;
			} else if (strcmp (argv[i] + 1, "hardware_circle") == 0 && ++i < argc &&
				sscanf (argv[i], "%d", &hardware_circle) == 1) {
				param_cnt++;
				continue;
			} else if (strcmp (argv[i] + 1, "in_file") == 0 && ++i < argc &&
				sscanf (argv[i], "%s", in_file) == 1) {
				param_cnt++;
				continue;
			} else if (strcmp (argv[i] + 1, "in2_file") == 0 && ++i < argc &&
				sscanf (argv[i], "%s", in2_file) == 1) {
				use_input2 = 1;
				param_cnt++;
				continue;
			} else if (strcmp (argv[i] + 1, "in3_file") == 0 && ++i < argc &&
				sscanf (argv[i], "%s", in3_file) == 1) {
				use_input3 = 1;
				param_cnt++;
				continue;
			} else if (strcmp (argv[i] + 1, "in4_file") == 0 && ++i < argc &&
				sscanf (argv[i], "%s", in4_file) == 1) {
				use_input4 = 1;
				param_cnt++;
				continue;
			} else if (strcmp (argv[i] + 1, "out_file") == 0 && ++i < argc &&
				sscanf (argv[i], "%s", out_file) == 1) {
				param_cnt++;
				continue;
			} else if (strcmp (argv[i] + 1, "static_fw_file") == 0 && ++i < argc &&
				sscanf (argv[i], "%s", static_fw_file) == 1) {
				param_cnt++;
				continue;
			} else if (strcmp (argv[i] + 1, "dump_fw_file") == 0 && ++i < argc &&
				sscanf (argv[i], "%s", dump_fw_file) == 1) {
				param_cnt++;
				continue;
			} else if (strcmp (argv[i] + 1, "mem_type") == 0 && ++i < argc &&
				sscanf (argv[i], "%d", &mem_type) == 1) {
				param_cnt++;
				continue;
			} else if (strcmp (argv[i] + 1, "stitch_mode") == 0 && ++i < argc &&
				sscanf (argv[i], "%d", &pano_param->stitch_mode) == 4) {
				param_cnt++;
				continue;
			} else if (strcmp (argv[i] + 1, "com_matrix") == 0 && ++i < argc) {
				double *com_matrix = pano_param->com_matrix[0];

				if (sscanf (argv[i], "%lf_%lf_%lf_%lf_%lf_%lf_%lf_%lf_%lf",
					&com_matrix[0], &com_matrix[1], &com_matrix[2],
					&com_matrix[3], &com_matrix[4], &com_matrix[5],
					&com_matrix[6], &com_matrix[7], &com_matrix[8]) == 9)
					param_cnt++;
				continue;
			} else if (strcmp (argv[i] + 1, "t_matrix1") == 0 && ++i < argc) {
				double *t_matrix0 = pano_param->t_matrix[0];

				if (sscanf (argv[i], "%lf_%lf_%lf_%lf_%lf_%lf_%lf_%lf_%lf",
					&t_matrix0[0], &t_matrix0[1], &t_matrix0[2],
					&t_matrix0[3], &t_matrix0[4], &t_matrix0[5],
					&t_matrix0[6], &t_matrix0[7], &t_matrix0[8]) == 9)
					param_cnt++;
				continue;
			} else if (strcmp (argv[i] + 1, "t_matrix2") == 0 && ++i < argc) {
				double *t_matrix1 = pano_param->t_matrix[1];

				if (sscanf (argv[i], "%lf_%lf_%lf_%lf_%lf_%lf_%lf_%lf_%lf",
					&t_matrix1[0], &t_matrix1[1], &t_matrix1[2],
					&t_matrix1[3], &t_matrix1[4], &t_matrix1[5],
					&t_matrix1[6], &t_matrix1[7], &t_matrix1[8]) == 9)
					param_cnt++;
				continue;
			} else if (strcmp (argv[i] + 1, "pano_clb1") == 0 && ++i < argc) {
				struct clb_param *pano_clb0       = &pano_param->t_clb[0];

				if (sscanf (argv[i], "%lf_%lf_%lf_%lf_%lf_%lf_%lf_%lf_%lf_%lf_%lf_%lf", &pano_clb0[0].fx, &pano_clb0[0].fy, &pano_clb0[0].cx, &pano_clb0[0].cy,
					&pano_clb0[0].k1, &pano_clb0[0].k2, &pano_clb0[0].k3, &pano_clb0[0].p1, &pano_clb0[0].p2, &pano_clb0[0].k4, &pano_clb0[0].k5, &pano_clb0[0].k6) == 12)
				param_cnt++;
				continue;
			} else if (strcmp (argv[i] + 1, "pano_clb2") == 0 && ++i < argc) {
				struct clb_param *pano_clb2       = &pano_param->t_clb[1];

				if (sscanf (argv[i], "%lf_%lf_%lf_%lf_%lf_%lf_%lf_%lf_%lf_%lf_%lf_%lf", &pano_clb2[0].fx, &pano_clb2[0].fy, &pano_clb2[0].cx, &pano_clb2[0].cy,
					&pano_clb2[0].k1, &pano_clb2[0].k2, &pano_clb2[0].k3, &pano_clb2[0].p1, &pano_clb2[0].p2, &pano_clb2[0].k4, &pano_clb2[0].k5, &pano_clb2[0].k6) == 12)
				param_cnt++;
				continue;
			} else if (strcmp (argv[i] + 1, "start_point1") == 0 && ++i < argc &&
				sscanf (argv[i], "%d_%d", &pano_param->start_point_x[0], &pano_param->start_point_y[0]) == 2) {
				param_cnt++;
				continue;
			} else if (strcmp (argv[i] + 1, "start_point2") == 0 && ++i < argc &&
				sscanf (argv[i], "%d_%d", &pano_param->start_point_x[1], &pano_param->start_point_y[1]) == 2) {
				param_cnt++;
				continue;
			} else if (strcmp (argv[i] + 1, "start_point3") == 0 && ++i < argc &&
				sscanf (argv[i], "%d_%d", &pano_param->start_point_x[2], &pano_param->start_point_y[2]) == 2) {
				param_cnt++;
				continue;
			} else if (strcmp (argv[i] + 1, "start_point4") == 0 && ++i < argc &&
				sscanf (argv[i], "%d_%d", &pano_param->start_point_x[3], &pano_param->start_point_y[3]) == 2) {
				param_cnt++;
				continue;
			} else if (strcmp (argv[i] + 1, "pano_num") == 0 && ++i < argc &&
				sscanf (argv[i], "%d", &pano_param->pano_num) == 1) {
				param_cnt++;
				continue;
			} else if (strcmp (argv[i] + 1, "pano_index") == 0 && ++i < argc &&
				sscanf (argv[i], "%d", &dewarp_params->pano_index) == 1) {
				param_cnt++;
				continue;
			} else if (strcmp (argv[i] + 1, "pano_size") == 0 && ++i < argc &&
				sscanf (argv[i], "%dx%d", &pano_param->width, &pano_param->height) == 2) {
				param_cnt++;
				continue;
			}
		}
	}

	if (param_cnt == 0) {
		printf("no valid param found\n");
		return -1;
	}

	printf("########## dewarp params ##########\n");
	printf("process_circle:firmware(%d)hardware(%d) win_num:%d color_mode:%d (0:YUV420_PLANAR 1:YUV420_SEMIPLANAR 2:YONLY)\n", firmware_circle, hardware_circle, dewarp_params->win_num, dewarp_params->color_mode);
	printf("   tile_x_step:%d tile_y_step:%d\n", dewarp_params->tile_x_step, dewarp_params->tile_y_step);
	printf("   input_param: width(%5d) height(%5d) offset_x(%5d) offset_y(%5d) fov(%5d) radius(%lf) fisheye(%d) nput_num(%d) pano_en(%d)\n",
		in->width, in->height, in->offset_x, in->offset_y, in->fov, in->radius, in->fisheye, in->input_num, in->pano_en);
	printf("     out_param: width(%5d) height(%5d)\n", out->width, out->height);

	printf("    proj_param:");
	for (i = 0; i < dewarp_params->win_num; i++) {
		if (i != 0)
			printf("              :");
		printf("projection_mode(%5d) pan(%5d) tilt(%5d) rotation(%5d) zoom(%5f) strength_hor(%5f) strength_ver(%5f) mirror(%5d) shx(%lf) shy(%lf) rotation_axis(pitch:%d yaw:%d roll:%d) fov:%d\n",
			proj[i].projection_mode, proj[i].pan, proj[i].tilt,
			proj[i].rotation, proj[i].zoom, proj[i].strength_hor, proj[i].strength_ver, proj[i].mirror,
			proj[i].shx, proj[i].shy, proj[i].pitch, proj[i].yaw, proj[i].roll, proj[i].fov);
		printf("correct_mode:%d k(%lf %lf %lf %lf)\n", proj[i].correct_mode, proj[i].k[0], proj[i].k[1], proj[i].k[2], proj[i].k[3]);
		printf("correct_str_en:%d correct_str:%5f\n", proj[i].correct_str_en, proj[i].correct_str);
	}

	printf("     clb_param:");
	for (i = 0; i < dewarp_params->win_num; i++) {
		if (i != 0)
			printf("              :");
		printf("fx(%5lf) fy(%5lf) cx(%5lf) cy(%5lf) k1(%5lf) k2(%5lf) k3(%5lf) p1(%5lf) p2(%5lf) k4(%5lf) k5(%5lf) k6(%5lf)\n",
			clb[i].fx, clb[i].fy, clb[i].cx, clb[i].cy, clb[i].k1, clb[i].k2, clb[i].k3,
			clb[i].p1, clb[i].p2, clb[i].k4, clb[i].k5, clb[i].k6);
	}

	printf("     meshin_param:");
	for (i = 0; i < dewarp_params->win_num; i++) {
		if (i != 0)
			printf("              :");
		printf("xstart(%5d) ystart(%5d) xlen(%5d) ylen(%5d) xstep(%5d) ystep(%5d) meshin_data_file(%s)\n",
			meshin[i].x_start, meshin[i].y_start, meshin[i].x_len, meshin[i].y_len,
			meshin[i].x_step, meshin[i].y_step, meshin_file[i]);
	}

	printf("       dptz_param:");
	printf("src_u(%5d)_src_v(%5d)_out_ww(%5d)_out_hh(%5d)_srB_uW(%5d)_srB_vW(%5d)_srB_ww(%5d)_srB_hh(%5d)_sc_ww(%5d)_sc_hh(%5d)\n",
		dptz_param->src_u,  dptz_param->src_v, dptz_param->out_ww, dptz_param->out_hh,
		dptz_param->srB_uW, dptz_param->srB_vW,dptz_param->srB_ww, dptz_param->srB_hh,
		dptz_param->sc_ww,  dptz_param->sc_hh);
	printf("                 :");
	printf("zoom_p(%5f)_zoom_q(%5f)_pixel_aspect_ratio_x(%5f)_pixel_aspect_ratio_y(%5f)\n",
		dptz_param->zoom_p, dptz_param->zoom_q,
		dptz_param->pixel_aspect_ratio_x, dptz_param->pixel_aspect_ratio_y);
	printf("                 :");
	printf("fx(%5f)_fy(%5f)_uC(%5f)_vC(%5f)_k1(%5f)_k2(%5f)_k3(%5f)_k4(%5f)_k5(%5f)_k6(%5f)_p1(%5f)_p2(%5f)\n",
		dptz_param->fx,dptz_param->fy, dptz_param->uC,dptz_param->vC,
		dptz_param->k1,dptz_param->k2,dptz_param->k3,dptz_param->k4,
		dptz_param->k5,dptz_param->k6,dptz_param->p1,dptz_param->p2);

	printf("     win_param:");
	for (i = 0; i < dewarp_params->win_num; i++) {
		if (i != 0)
			printf("           :");
		printf("win_start_x(%5d) win_end_x(%5d) win_start_y(%5d) win_end_y(%5d) img_start_x(%5d) img_end_x(%5d) img_start_y(%5d) img_end_y(%5d) %5d %5d\n",
			win[i].win_start_x, win[i].win_end_x, win[i].win_start_y, win[i].win_end_y,
			win[i].img_start_x, win[i].img_end_x, win[i].img_start_y, win[i].img_end_y,
			win[i].mesh_x_len, win[i].mesh_y_len);
		printf("crop_en:%d crop_x_start:%d crop_y_start:%d\n", win[i].crop_en, win[i].crop_x_start, win[i].crop_y_start);
	}
	printf("	   mem_type:%d, 0:ion 1:gdc_dmabuf\n", mem_type);
	printf("    proc_param:");
	printf("intrp(%d) replace(%d,%d,%d) edge(%d,%d,%d)\n", proc_param->intrp_mode,
		proc_param->replace_0, proc_param->replace_1, proc_param->replace_2,
		proc_param->edge_0, proc_param->edge_1, proc_param->edge_2);
#if 0
	if (dewarp_params->prm_mode == 4 || dewarp_params->prm_mode == 5) {
		printf("eis_correct_matrix:");
		for (i = 0; i < 9; i++)
			printf("%f ", dewarp_params->eis_correct_matrix[i]);
		printf("\n");
	}
#endif
	printf("com_matrix:\n");
	printf("%f %f %f %f %f %f %f %f %f\n",
		pano_param->com_matrix[0][0], pano_param->com_matrix[0][1], pano_param->com_matrix[0][2],
		pano_param->com_matrix[0][3], pano_param->com_matrix[0][4], pano_param->com_matrix[0][5],
		pano_param->com_matrix[0][6], pano_param->com_matrix[0][7], pano_param->com_matrix[0][8]);
	for (i = 0; i < 2; i ++) {
	printf("t_matrix[%d]:\n", i);
	printf("%f %f %f %f %f %f %f %f %f\n",
		pano_param->t_matrix[i][0], pano_param->t_matrix[i][1], pano_param->t_matrix[i][2],
		pano_param->t_matrix[i][3], pano_param->t_matrix[i][4], pano_param->t_matrix[i][5],
		pano_param->t_matrix[i][6], pano_param->t_matrix[i][7], pano_param->t_matrix[i][8]);
	}
	for (i = 0; i < 2; i ++) {
	printf("t_clb[%d]\n", i);
	printf("fx(%5lf) fy(%5lf) cx(%5lf) cy(%5lf) k1(%5lf) k2(%5lf) k3(%5lf) p1(%5lf) p2(%5lf) k4(%5lf) k5(%5lf) k6(%5lf)\n",
		pano_param->t_clb[i].fx, pano_param->t_clb[i].fy, pano_param->t_clb[i].cx, pano_param->t_clb[i].cy,
		pano_param->t_clb[i].k1, pano_param->t_clb[i].k2, pano_param->t_clb[i].k3, pano_param->t_clb[i].p1, pano_param->t_clb[i].p2,
		pano_param->t_clb[i].k4, pano_param->t_clb[i].k5, pano_param->t_clb[i].k6);
	}
	printf("start_point_x[0](%5d), start_point_y[0](%5d), start_point_x[1](%5d), start_point_y[1](%5d)\n",
		pano_param->start_point_x[0], pano_param->start_point_y[0], pano_param->start_point_x[1], pano_param->start_point_y[1]);
	printf("start_point_x[2](%5d), start_point_y[2](%5d), start_point_x[3](%5d), start_point_y[3](%5d)\n",
		pano_param->start_point_x[2], pano_param->start_point_y[2], pano_param->start_point_x[3], pano_param->start_point_y[3]);
	printf("pano num(%5d) stitch_mode(%5d)\n", pano_param->pano_num, pano_param->stitch_mode);
	printf("       in_file:%s in2_file:%s in3_file:%s in4_file:%s out_file:%s\n",
		in_file, in2_file, in3_file, in4_file, out_file);
	if (strlen(static_fw_file))
		printf("       static_fw_file:%s\n", static_fw_file);
	printf("########################################\n");
	printf("\n");
	printf("\n");

	return 0;
}

static int ion_alloc_mem(unsigned int ion_dev_fd, unsigned int alloc_bytes, int cache);
static int get_file_size(char *file_name);
static int aml_read_file(int shared_fd, const char* file_name, int read_bytes);
static int aml_write_file(int shared_fd, const char* file_name, int write_bytes);
static void ion_release_mem(int shared_fd);
static int dewarp_to_libgdc_format(int dewarp_format);

int main(int argc, char** argv)
{
	int i, j;
	unsigned long stime;
	struct dewarp_params dewarp_params;
	struct input_param *in   = &dewarp_params.input_param;
	struct output_param *out = &dewarp_params.output_param;

	struct gdc_usr_ctx_s ctx;
	int i_y_stride = 0;
	int i_c_stride = 0;
	int i2_y_stride = 0;
	int i2_c_stride = 0;
	int i3_y_stride = 0;
	int i3_c_stride = 0;
	int i4_y_stride = 0;
	int i4_c_stride = 0;
	int o_y_stride = 0;
	int o_c_stride = 0;
	int i_width  = 0;
	int i_height = 0;
	int i2_width  = 0;
	int i2_height = 0;
	int i3_width  = 0;
	int i3_height = 0;
	int i4_width  = 0;
	int i4_height = 0;
	int o_width  = 0;
	int o_height = 0;
	int format;
	int plane_number = 1;
	struct gdc_settings_ex *gdc_gs = NULL;
	int ret = -1;
	unsigned int i_len = 0;
	unsigned int o_len = 0;
	int in_shared_fd  = -1;
	int in2_shared_fd  = -1;
	int in3_shared_fd  = -1;
	int in4_shared_fd  = -1;
	int out_shared_fd = -1;
	int firmware_shared_fd = -1;
	int fw_len = 300 * 1024;           /* 300KB, just for test */
	int fw_bytes = 0;
	int *fw_buffer = NULL;
	int heap_fd = -1, dmabuf_fd = -1;
	int uvswap_enable = 0;

	memset(&dewarp_params, 0, sizeof(struct dewarp_params));
	ret = parse_command_line(argc, argv, &dewarp_params);
	if (ret < 0)
		return -1;

	/* for meshin_mode, give meshin_data_table to dewarp_params */
	if(dewarp_params.prm_mode == 2) {
		float tmp;

		for (i = 0; i < dewarp_params.win_num; i++) {
			FILE *fp_meshin_file = NULL;
			int data_num = dewarp_params.meshin_param[i].x_len *
					    dewarp_params.meshin_param[i].y_len * 2;

			/* read mesh data from txt, just for test*/
			fp_meshin_file = fopen(meshin_file[i],"r");
			if(fp_meshin_file == NULL) {
				printf("mesh table input file(%s) open failed!\n",
					  meshin_file[i]);
				return -1;
			}

			meshin_data_table[i] = (float *)calloc(data_num, sizeof(float));
			for(j = 0; j < data_num; j++) {
				if (fscanf(fp_meshin_file, "%f", &tmp) < 0)
					printf("read mesh error, j:%x\n", j);
				meshin_data_table[i][j]= tmp;
			}
			fclose(fp_meshin_file);

			/* give it to dewarp_params */
			dewarp_params.meshin_param[i].meshin_data_table = meshin_data_table[i];
		}
	}


	ctx.custom_fw = 0;                 /* not use builtin fw */
	ctx.mem_type = mem_type ? AML_GDC_MEM_DMABUF : AML_GDC_MEM_ION;
					/* 0:use ION memory 1: use GDC dmabuf */
	ctx.plane_number = plane_number;   /* data in one continuous mem block */
	ctx.dev_type = AML_GDC;            /* dewarp */

	if (dewarp_params.color_mode & UVSWAP_ENABLE) {
		uvswap_enable = 1;
		dewarp_params.color_mode &= ~UVSWAP_ENABLE;
	}

	format = dewarp_to_libgdc_format(dewarp_params.color_mode);

	i_width  = in->width;
	i_height = in->height;
	if (use_input2) {
		i2_width  = in->width;
		i2_height = in->height;
	}
	if (use_input3) {
		i3_width  = in->width;
		i3_height = in->height;
	}
	if (use_input4) {
		i4_width  = in->width;
		i4_height = in->height;
	}
	o_width  = out->width;
	o_height = out->height;

	if (format == NV12) {
		i_y_stride = AXI_WORD_ALIGN(i_width);
		o_y_stride = AXI_WORD_ALIGN(o_width);
		i_c_stride = AXI_WORD_ALIGN(i_width);
		o_c_stride = AXI_WORD_ALIGN(o_width);
	} else if (format == YV12) {
		i_c_stride = AXI_WORD_ALIGN(i_width / 2);
		o_c_stride = AXI_WORD_ALIGN(o_width / 2);
		i_y_stride = i_c_stride * 2;
		o_y_stride = o_c_stride * 2;
	} else if (format == Y_GREY) {
		i_y_stride = AXI_WORD_ALIGN(i_width);
		o_y_stride = AXI_WORD_ALIGN(o_width);
		i_c_stride = 0;
		o_c_stride = 0;
	} else {
		E_GDC("Error unknown format\n");
		return ret;
	}

	gdc_gs = &ctx.gs_ex;

	if (use_input2) {
		i2_y_stride = i_y_stride;
		i2_c_stride = i_c_stride;
	}
	if (use_input3) {
		i3_y_stride = i_y_stride;
		i3_c_stride = i_c_stride;
	}
	if (use_input4) {
		i4_y_stride = i_y_stride;
		i4_c_stride = i_c_stride;
	}
	gdc_gs->gdc_config.input_width[0] = i_width;
	gdc_gs->gdc_config.input_height[0] = i_height;
	gdc_gs->gdc_config.input_y_stride[0] = i_y_stride;
	gdc_gs->gdc_config.input_c_stride[0] = i_c_stride;
	gdc_gs->gdc_config.input_width[1] = i2_width;
	gdc_gs->gdc_config.input_height[1] = i2_height;
	gdc_gs->gdc_config.input_y_stride[1] = i2_y_stride;
	gdc_gs->gdc_config.input_c_stride[1] = i2_c_stride;
	gdc_gs->gdc_config.input_width[2] = i3_width;
	gdc_gs->gdc_config.input_height[2] = i3_height;
	gdc_gs->gdc_config.input_y_stride[2] = i3_y_stride;
	gdc_gs->gdc_config.input_c_stride[2] = i3_c_stride;
	gdc_gs->gdc_config.input_width[3] = i4_width;
	gdc_gs->gdc_config.input_height[3] = i4_height;
	gdc_gs->gdc_config.input_y_stride[3] = i4_y_stride;
	gdc_gs->gdc_config.input_c_stride[3] = i4_c_stride;
	gdc_gs->gdc_config.output_width = o_width;
	gdc_gs->gdc_config.output_height = o_height;
	gdc_gs->gdc_config.output_y_stride = o_y_stride;
	gdc_gs->gdc_config.output_c_stride = o_c_stride;
	gdc_gs->gdc_config.format = format | (uvswap_enable ? UVSWAP_ENABLE : 0);
	gdc_gs->magic = sizeof(*gdc_gs);

	ret = gdc_create_ctx(&ctx);
	if (ret < 0)
		goto release_meshin_buf;

	if (mem_type == AML_GENERIC_DMABUF) {
		/* system heap for test */
		heap_fd = dmabuf_heap_open(GENERIC_HEAP);
		if (heap_fd < 0)
			goto destroy_ctx;
	}

	if (format == NV12 || format == YV12)
		i_len = i_y_stride * i_height * 3 / 2;
	else if (format == Y_GREY)
		i_len = i_y_stride * i_height;

	if (format == NV12 || format == YV12)
		o_len = o_y_stride * o_height * 3 / 2;
	else if (format == Y_GREY)
		o_len = o_y_stride * o_height;

	/* firmware buffer */
	if (mem_type == AML_GDC_MEM_ION)
		ret = ion_alloc_mem(ctx.ion_fd, fw_len /*bytes*/, 0);
	else if (mem_type == AML_GENERIC_DMABUF)
		ret = dmabuf_heap_alloc(heap_fd, fw_len /*bytes*/, 0, &dmabuf_fd);
	else
		ret = gdc_alloc_mem(&ctx, fw_len /*bytes*/, CONFIG_BUFF_TYPE);
	if (ret < 0)
		goto close_generic_heap;

	if (mem_type == AML_GENERIC_DMABUF)
		firmware_shared_fd = dmabuf_fd;
	else
		firmware_shared_fd = ret;

	/* input image buffer */
	if (mem_type == AML_GDC_MEM_ION)
		ret = ion_alloc_mem(ctx.ion_fd, i_len /*bytes*/, 0);
	else if (mem_type == AML_GENERIC_DMABUF)
		ret = dmabuf_heap_alloc(heap_fd, i_len /*bytes*/, 0, &dmabuf_fd);
	else
		ret = gdc_alloc_mem(&ctx, i_len /*bytes*/, INPUT_BUFF_TYPE);
	if (ret < 0)
		goto release_fw_buf;

	if (mem_type == AML_GENERIC_DMABUF)
		in_shared_fd = dmabuf_fd;
	else
		in_shared_fd = ret;

	/* input2 image buffer */
	if (use_input2) {
		if (mem_type == AML_GDC_MEM_ION)
			ret = ion_alloc_mem(ctx.ion_fd, i_len /*bytes*/, 0);
		else if (mem_type == AML_GENERIC_DMABUF)
			ret = dmabuf_heap_alloc(heap_fd, i_len /*bytes*/, 0, &dmabuf_fd);
		else
			ret = gdc_alloc_mem(&ctx, i_len /*bytes*/, INPUT_BUFF_TYPE);
		if (ret < 0)
			goto release_in_buf;

		if (mem_type == AML_GENERIC_DMABUF)
			in2_shared_fd = dmabuf_fd;
		else
			in2_shared_fd = ret;
	}

	/* input3 image buffer */
	if (use_input3) {
		if (mem_type == AML_GDC_MEM_ION)
			ret = ion_alloc_mem(ctx.ion_fd, i_len /*bytes*/, 0);
		else if (mem_type == AML_GENERIC_DMABUF)
			ret = dmabuf_heap_alloc(heap_fd, i_len /*bytes*/, 0, &dmabuf_fd);
		else
			ret = gdc_alloc_mem(&ctx, i_len /*bytes*/, INPUT_BUFF_TYPE);
		if (ret < 0)
			goto release_in2_buf;

		if (mem_type == AML_GENERIC_DMABUF)
			in3_shared_fd = dmabuf_fd;
		else
			in3_shared_fd = ret;
	}

	/* input4 image buffer */
	if (use_input4) {
		if (mem_type == AML_GDC_MEM_ION)
			ret = ion_alloc_mem(ctx.ion_fd, i_len /*bytes*/, 0);
		else if (mem_type == AML_GENERIC_DMABUF)
			ret = dmabuf_heap_alloc(heap_fd, i_len /*bytes*/, 0, &dmabuf_fd);
		else
			ret = gdc_alloc_mem(&ctx, i_len /*bytes*/, INPUT_BUFF_TYPE);
		if (ret < 0)
			goto release_in3_buf;

		if (mem_type == AML_GENERIC_DMABUF)
			in4_shared_fd = dmabuf_fd;
		else
			in4_shared_fd = ret;
	}

	/* output image buffer */
	if (mem_type == AML_GDC_MEM_ION)
		ret = ion_alloc_mem(ctx.ion_fd, o_len /*bytes*/, 0);
	else if (mem_type == AML_GENERIC_DMABUF)
		ret = dmabuf_heap_alloc(heap_fd, o_len /*bytes*/, 0, &dmabuf_fd);
	else
		ret = gdc_alloc_mem(&ctx, o_len /*bytes*/, OUTPUT_BUFF_TYPE);
	if (ret < 0)
		goto release_in4_buf;

	if (mem_type == AML_GENERIC_DMABUF)
		out_shared_fd = dmabuf_fd;
	else
		out_shared_fd = ret;
	gdc_gs->config_buffer.plane_number = plane_number;
	gdc_gs->config_buffer.mem_alloc_type = ctx.mem_type;
	gdc_gs->config_buffer.shared_fd = firmware_shared_fd;

	gdc_gs->input_buffer.plane_number = plane_number;
	gdc_gs->input_buffer.mem_alloc_type = ctx.mem_type;
	gdc_gs->input_buffer.shared_fd = in_shared_fd;

	gdc_gs->input2_buffer.plane_number = plane_number;
	gdc_gs->input2_buffer.mem_alloc_type = ctx.mem_type;
	gdc_gs->input2_buffer.shared_fd = in2_shared_fd;

	gdc_gs->input3_buffer.plane_number = plane_number;
	gdc_gs->input3_buffer.mem_alloc_type = ctx.mem_type;
	gdc_gs->input3_buffer.shared_fd = in3_shared_fd;

	gdc_gs->input4_buffer.plane_number = plane_number;
	gdc_gs->input4_buffer.mem_alloc_type = ctx.mem_type;
	gdc_gs->input4_buffer.shared_fd = in4_shared_fd;

	gdc_gs->output_buffer.plane_number = plane_number;
	gdc_gs->output_buffer.mem_alloc_type = ctx.mem_type;
	gdc_gs->output_buffer.shared_fd = out_shared_fd;

	ret = aml_read_file(in_shared_fd, in_file, i_len);
	if (ret < 0)
		goto release_out_buf;

	if (use_input2) {
		ret = aml_read_file(in2_shared_fd, in2_file, i_len);
		if (ret < 0)
			goto release_out_buf;
	}

	if (use_input3) {
		ret = aml_read_file(in3_shared_fd, in3_file, i_len);
		if (ret < 0)
			goto release_out_buf;
	}

	if (use_input4) {
		ret = aml_read_file(in4_shared_fd, in4_file, i_len);
		if (ret < 0)
			goto release_out_buf;
	}

	fw_buffer = (int *)mmap(NULL, fw_len,
			PROT_READ | PROT_WRITE, MAP_SHARED, firmware_shared_fd, 0);
	if (!fw_buffer) {
		printf("%s,%d,mmap failed,Not enough memory\n",__func__, __LINE__);
		goto release_out_buf;
	}

	/* use static or dynamic config */
	if (strlen(static_fw_file)) {
		fw_bytes = get_file_size(static_fw_file);
		ret = aml_read_file(firmware_shared_fd, static_fw_file, fw_bytes);
		if (ret < 0)
			goto release_out_buf;
	} else {
		stime = myclock();
		for (i = 0; i< firmware_circle; i++)
			ret = dewarp_gen_config(&dewarp_params, fw_buffer);

		printf("fw generation time=%ld ms, total FW bytes:%d\n", myclock() - stime, ret);
		fw_bytes = ret;
	}

	if (mem_type == AML_GDC_MEM_DMABUF) {
		gdc_sync_for_device_mem(&ctx, firmware_shared_fd);
		gdc_sync_for_device_mem(&ctx, in_shared_fd);
		if (use_input2)
			gdc_sync_for_device_mem(&ctx, in2_shared_fd);
		if (use_input3)
			gdc_sync_for_device_mem(&ctx, in3_shared_fd);
		if (use_input4)
			gdc_sync_for_device_mem(&ctx, in4_shared_fd);
	}

	stime = myclock();
	for (i = 0; i< hardware_circle; i++) {
		ret = gdc_process(&ctx);
		if (ret < 0) {
			E_GDC("ioctl failed\n");
			goto release_out_buf;
		}
	}

	if (mem_type == AML_GDC_MEM_DMABUF)
		gdc_sync_for_cpu_mem(&ctx, out_shared_fd);

	printf("driver(HW) time=%ld ms\n", myclock() - stime);

	munmap(fw_buffer, fw_len);

	if (out_file[0] != 0) {
		printf("write out file\n");
		aml_write_file(out_shared_fd, out_file, o_len);
	}
	if (dump_fw_file[0] != 0) {
		printf("write firmware file\n");
		aml_write_file(firmware_shared_fd, dump_fw_file, fw_bytes);
	}

release_out_buf:
	if (mem_type == AML_GDC_MEM_ION)
		ion_release_mem(out_shared_fd);
	else if (mem_type == AML_GENERIC_DMABUF)
		dmabuf_heap_release(out_shared_fd);
	else
		gdc_release_mem(out_shared_fd);
release_in4_buf:
	if (use_input4) {
		if (mem_type == AML_GDC_MEM_ION)
			ion_release_mem(in4_shared_fd);
		else if (mem_type == AML_GENERIC_DMABUF)
			dmabuf_heap_release(in4_shared_fd);
		else
			gdc_release_mem(in4_shared_fd);
	}
release_in3_buf:
	if (use_input3) {
		if (mem_type == AML_GDC_MEM_ION)
			ion_release_mem(in3_shared_fd);
		else if (mem_type == AML_GENERIC_DMABUF)
			dmabuf_heap_release(in3_shared_fd);
		else
			gdc_release_mem(in3_shared_fd);
	}
release_in2_buf:
	if (use_input2) {
		if (mem_type == AML_GDC_MEM_ION)
			ion_release_mem(in2_shared_fd);
		else if (mem_type == AML_GENERIC_DMABUF)
			dmabuf_heap_release(in2_shared_fd);
		else
			gdc_release_mem(in2_shared_fd);
	}
release_in_buf:
	if (mem_type == AML_GDC_MEM_ION)
		ion_release_mem(in_shared_fd);
	else if (mem_type == AML_GENERIC_DMABUF)
		dmabuf_heap_release(in_shared_fd);
	else
		gdc_release_mem(in_shared_fd);
release_fw_buf:
	if (mem_type == AML_GDC_MEM_ION)
		ion_release_mem(firmware_shared_fd);
	else if (mem_type == AML_GENERIC_DMABUF)
		dmabuf_heap_release(firmware_shared_fd);
	else
		gdc_release_mem(firmware_shared_fd);
close_generic_heap:
	if (mem_type == AML_GENERIC_DMABUF)
		dmabuf_heap_close(heap_fd);
destroy_ctx:
	gdc_destroy_ctx(&ctx);
release_meshin_buf:
	if (dewarp_params.prm_mode == 2) {
		for (i = 0; i < dewarp_params.win_num; i++)
		free(meshin_data_table[i]);
	}

	return ret;
}

static int ion_alloc_mem(unsigned int ion_dev_fd, unsigned int alloc_bytes, int cache)
{
	int ret = -1;
	IONMEM_AllocParams ion_alloc_param;

	if (!ion_dev_fd || !alloc_bytes) {
		printf("ion alloc failed\n");
		return -1;
	}
	cache = cache ? true : false;
	ret = ion_mem_alloc(ion_dev_fd, alloc_bytes, &ion_alloc_param, cache);
	if (ret < 0) {
		printf("%s,%d,Not enough memory\n",__func__, __LINE__);
		return -1;
	}

	return ion_alloc_param.mImageFd;
}

static int get_file_size(char *file_name)
{
	int f_size = -1;
	FILE *fp = NULL;

	if (file_name == NULL) {
		E_GDC("Error file name\n");
		return f_size;
	}

	fp = fopen(file_name, "rb");
	if (fp == NULL) {
		E_GDC("Error open file %s\n", file_name);
		return f_size;
	}

	fseek(fp, 0, SEEK_END);

	f_size = ftell(fp);

	fclose(fp);

	D_GDC("%s: size %d\n", file_name, f_size);

	return f_size;
}

static int aml_read_file(int shared_fd, const char* file_name, int read_bytes)
{
	int fd = -1;
	int read_num = 0;
	char *vaddr = NULL;

	if (shared_fd < 0 || !file_name || !read_bytes) {
		printf("%s:wrong paras, shared_fd:%d read_bytes:%d file_name:%s\n",
			__func__, shared_fd, read_bytes, file_name);
		return -1;
	}
	vaddr = (char*)mmap(NULL, read_bytes,
			PROT_READ | PROT_WRITE, MAP_SHARED, shared_fd, 0);
	if (!vaddr) {
		printf("%s,%d,mmap failed,Not enough memory\n",__func__, __LINE__);
		return -1;
	}

	fd = open(file_name, O_RDONLY);
	if (fd < 0) {
		printf("read source file:%s open error\n", file_name);
		munmap(vaddr, read_bytes);
		return -1;
	}

	read_num = read(fd, vaddr, read_bytes);
	if (read_num <= 0) {
		printf("read file read_num=%d error\n",read_num);
		close(fd);
		munmap(vaddr, read_bytes);
		return -1;
	}

	close(fd);
	munmap(vaddr, read_bytes);

	return 0;
}

static int aml_write_file(int shared_fd, const char* file_name, int write_bytes)
{
	int fd = -1;
	int write_num = 0;
	char *vaddr = NULL;

	if (shared_fd < 0 || !file_name || !write_bytes) {
		printf("%s:wrong paras, shared_fd:%d write_bytes:%d file_name:%s\n",
			__func__, shared_fd, write_bytes, file_name);
		return -1;
	}

	vaddr = (char*)mmap(NULL, write_bytes,
			PROT_READ | PROT_WRITE, MAP_SHARED, shared_fd, 0);
	if (!vaddr) {
		printf("%s,%d,mmap failed,Not enough memory\n",__func__, __LINE__);
		return -1;
	}

	fd = open(file_name, O_RDWR | O_CREAT, 0660);
	if (fd < 0) {
		printf("write file:%s open error\n", file_name);
		munmap(vaddr, write_bytes);
		return -1;
	}

	write_num = write(fd, vaddr, write_bytes);
	if (write_num <= 0) {
		printf("write file write_num=%d error\n", write_num);
		close(fd);
		munmap(vaddr, write_bytes);
		return -1;
	}

	printf("save image 0x%x 0x%x 0x%x 0x%x 0x%x 0x%x 0x%x 0x%x\n",
		((char *)vaddr)[0], ((char *)vaddr)[1], ((char *)vaddr)[2], ((char *)vaddr)[3],
		((char *)vaddr)[4], ((char *)vaddr)[5], ((char *)vaddr)[6], ((char *)vaddr)[7]);
	close(fd);
	munmap(vaddr, write_bytes);

	return 0;
}

static void ion_release_mem(int shared_fd)
{
	close(shared_fd);
}

static int dewarp_to_libgdc_format(int dewarp_format)
{
	int ret = 0;

	switch (dewarp_format) {
	case YUV420_PLANAR:
		ret = YV12;
		break;
	case YUV420_SEMIPLANAR:
		ret = NV12;
		break;
	case YONLY:
		ret = Y_GREY;
		break;
	default:
		printf("format is wrong\n");
		break;
	}

	return ret;
}

