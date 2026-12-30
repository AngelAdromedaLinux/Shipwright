#pragma once

#ifdef __cplusplus
extern "C" {
#endif

int FreeCam_IsEnabled(void);
int FreeCam_ShouldHideHud(void);
int FreeCam_ShouldHideLink(void);
void FreeCam_UpdateC(float eye[3], float at[3], float up[3], float* fov);
void FreeCam_DrawUI(void);

#ifdef __cplusplus
}
#endif