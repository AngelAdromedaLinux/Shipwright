#include "FreeCam.h"

#include <cmath>
#include <imgui.h>

namespace {
struct Vec3 {
    float x;
    float y;
    float z;
};

bool sEnabled = false;
bool sPrevEnabled = false;
bool sInitialized = false;
bool sHideHud = false;
bool sHideLink = false;

Vec3 sPos = { 0.0f, 0.0f, 0.0f };
float sYaw = 0.0f;
float sPitch = 0.0f;
float sSpeed = 300.0f;
float sFov = 60.0f;
float sSensitivity = 0.005f;
int sLastFrameCount = -1;
int sLastToggleFrame = -1;

float ClampFloat(float v, float lo, float hi) {
    if (v < lo) return lo;
    if (v > hi) return hi;
    return v;
}

void ComputeBasis(float yaw, float pitch, Vec3& forward, Vec3& right) {
    float cosPitch = std::cos(pitch);
    forward.x = cosPitch * std::sin(yaw);
    forward.y = std::sin(pitch);
    forward.z = cosPitch * std::cos(yaw);

    float len = std::sqrt(forward.z * forward.z + forward.x * forward.x);
    if (len > 0.0001f) {
        right.x = -forward.z / len;
        right.y = 0.0f;
        right.z = forward.x / len;
    } else {
        right.x = -1.0f;
        right.y = 0.0f;
        right.z = 0.0f;
    }
}
} // namespace

extern "C" int FreeCam_IsEnabled(void) {
    if (ImGui::GetCurrentContext() != nullptr) {
        int currentFrame = ImGui::GetFrameCount();
        if (currentFrame != sLastToggleFrame) {
            sLastToggleFrame = currentFrame;
            ImGuiIO& io = ImGui::GetIO();
            if (!io.WantTextInput && ImGui::IsKeyPressed(ImGuiKey_F4, false)) {
                sEnabled = !sEnabled;
            }
        }
    }
    if (sEnabled && !sPrevEnabled) {
        sInitialized = false;
        sLastFrameCount = -1;
    }
    sPrevEnabled = sEnabled;
    return sEnabled ? 1 : 0;
}

extern "C" int FreeCam_ShouldHideHud(void) {
    return sHideHud ? 1 : 0;
}

extern "C" int FreeCam_ShouldHideLink(void) {
    return sHideLink ? 1 : 0;
}

extern "C" void FreeCam_UpdateC(float eye[3], float at[3], float up[3], float* fov) {
    if (!sInitialized) {
        sPos.x = eye[0];
        sPos.y = eye[1];
        sPos.z = eye[2];

        float dx = at[0] - eye[0];
        float dy = at[1] - eye[1];
        float dz = at[2] - eye[2];
        float dist = std::sqrt(dx * dx + dy * dy + dz * dz);
        if (dist > 0.0001f) {
            sYaw = std::atan2(dx, dz);
            sPitch = std::asin(ClampFloat(dy / dist, -1.0f, 1.0f));
        }
        if (fov != nullptr && *fov > 1.0f && *fov < 170.0f) {
            sFov = *fov;
        }
        sInitialized = true;
    }

    Vec3 forward = { 0.0f, 0.0f, 1.0f };
    Vec3 right = { -1.0f, 0.0f, 0.0f };

    if (ImGui::GetCurrentContext() != nullptr) {
        ImGuiIO& io = ImGui::GetIO();
        int currentFrame = ImGui::GetFrameCount();

        if (currentFrame != sLastFrameCount) {
            sLastFrameCount = currentFrame;

            if (!io.WantTextInput) {
                if (ImGui::IsMouseDown(ImGuiMouseButton_Right)) {
                    sYaw -= io.MouseDelta.x * sSensitivity;
                    sPitch -= io.MouseDelta.y * sSensitivity;
                    sPitch = ClampFloat(sPitch, -1.55f, 1.55f);
                }

                ComputeBasis(sYaw, sPitch, forward, right);

                float dt = ClampFloat(io.DeltaTime, 0.0f, 0.1f);
                float step = sSpeed * dt * (io.KeyShift ? 3.0f : 1.0f);

                if (ImGui::IsKeyDown(ImGuiKey_W)) {
                    sPos.x += forward.x * step;
                    sPos.y += forward.y * step;
                    sPos.z += forward.z * step;
                }
                if (ImGui::IsKeyDown(ImGuiKey_S)) {
                    sPos.x -= forward.x * step;
                    sPos.y -= forward.y * step;
                    sPos.z -= forward.z * step;
                }
                if (ImGui::IsKeyDown(ImGuiKey_D)) {
                    sPos.x += right.x * step;
                    sPos.z += right.z * step;
                }
                if (ImGui::IsKeyDown(ImGuiKey_A)) {
                    sPos.x -= right.x * step;
                    sPos.z -= right.z * step;
                }
                if (ImGui::IsKeyDown(ImGuiKey_E) || ImGui::IsKeyDown(ImGuiKey_Space)) {
                    sPos.y += step;
                }
                if (ImGui::IsKeyDown(ImGuiKey_Q) || ImGui::IsKeyDown(ImGuiKey_LeftCtrl)) {
                    sPos.y -= step;
                }
            }
        }
    }

    ComputeBasis(sYaw, sPitch, forward, right);

    eye[0] = sPos.x;
    eye[1] = sPos.y;
    eye[2] = sPos.z;

    at[0] = sPos.x + forward.x * 100.0f;
    at[1] = sPos.y + forward.y * 100.0f;
    at[2] = sPos.z + forward.z * 100.0f;

    up[0] = 0.0f;
    up[1] = 1.0f;
    up[2] = 0.0f;

    if (fov != nullptr) {
        *fov = sFov;
    }
}

extern "C" void FreeCam_DrawUI(void) {
    ImGui::Checkbox("Activar FreeCam (F4)", &sEnabled);
    ImGui::SliderFloat("Velocidad", &sSpeed, 20.0f, 1500.0f, "%.0f");
    ImGui::SliderFloat("FOV (Zoom)", &sFov, 15.0f, 120.0f, "%.1f");
    ImGui::SliderFloat("Sensibilidad", &sSensitivity, 0.001f, 0.02f, "%.4f");
    ImGui::Checkbox("Ocultar HUD (en vivo)", &sHideHud);
    ImGui::Checkbox("Ocultar a Link", &sHideLink);
    if (ImGui::Button("Recapturar posicion actual")) {
        sInitialized = false;
    }
    ImGui::TextWrapped("WASD mover | E/Espacio subir | Q/Ctrl bajar | Shift x3 rapido | Clic derecho + raton girar | F4 activar/apagar");
}