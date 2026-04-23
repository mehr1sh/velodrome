#include "texture.h"
#include <stb_image.h>
#include <iostream>
#include <vector>
#include <cmath>
#include <cstdlib>

// ---------- file-based loader ----------
GLuint loadTexture(const std::string& path)
{
    GLuint id;
    glGenTextures(1, &id);
    int w, h, ch;
    stbi_set_flip_vertically_on_load(true);
    unsigned char* data = stbi_load(path.c_str(), &w, &h, &ch, 0);
    GLenum fmt = (ch == 4) ? GL_RGBA : GL_RGB;
    if (data) {
        glBindTexture(GL_TEXTURE_2D, id);
        glTexImage2D(GL_TEXTURE_2D, 0, fmt, w, h, 0, fmt, GL_UNSIGNED_BYTE, data);
        glGenerateMipmap(GL_TEXTURE_2D);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_REPEAT);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_REPEAT);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR_MIPMAP_LINEAR);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
        stbi_image_free(data);
    } else {
        std::cerr << "Failed to load texture: " << path << "\n";
        glDeleteTextures(1, &id);
        return 0;
    }
    return id;
}

// ---------- helpers ----------
static inline float hash(int x, int y) {
    int n = x + y * 57;
    n = (n << 13) ^ n;
    return 1.0f - ((n * (n * n * 15731 + 789221) + 1376312589) & 0x7fffffff) / 1073741824.0f;
}
static inline float smoothNoise(float x, float y) {
    int ix = (int)x, iy = (int)y;
    float fx = x - ix, fy = y - iy;
    float v00=hash(ix,iy), v10=hash(ix+1,iy), v01=hash(ix,iy+1), v11=hash(ix+1,iy+1);
    float tx = fx*fx*(3-2*fx), ty = fy*fy*(3-2*fy);
    return v00 + (v10-v00)*tx + (v01-v00)*ty + (v00-v10-v01+v11)*tx*ty;
}

static void uploadTexture(GLuint id, const std::vector<unsigned char>& buf, int w, int h)
{
    glBindTexture(GL_TEXTURE_2D, id);
    glTexImage2D(GL_TEXTURE_2D, 0, GL_RGB, w, h, 0, GL_RGB, GL_UNSIGNED_BYTE, buf.data());
    glGenerateMipmap(GL_TEXTURE_2D);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_REPEAT);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_REPEAT);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR_MIPMAP_LINEAR);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
}

// ---------- procedural generators ----------
GLuint genProceduralTexture(const std::string& type, int w, int h)
{
    GLuint id; glGenTextures(1, &id);
    std::vector<unsigned char> buf(w * h * 3);

    for (int y = 0; y < h; y++) {
        for (int x = 0; x < w; x++) {
            int idx = (y * w + x) * 3;
            float nx = (float)x / w * 8.0f;
            float ny = (float)y / h * 8.0f;
            float n  = smoothNoise(nx, ny) * 0.5f + 0.5f;

            if (type == "asphalt") {
                // Very dark grey with fine grain
                float grain = smoothNoise(nx * 4, ny * 4) * 0.05f;
                float r = 0.18f + grain + n * 0.04f;
                // yellow/white dashed line at the center
                bool dash = (y > h/2 - 3 && y < h/2 + 3) && ((x % 32) < 20);
                unsigned char vr = (unsigned char)(dash ? 220 : r * 255.0f);
                unsigned char vg = (unsigned char)(dash ? 180 : r * 255.0f);
                unsigned char vb = (unsigned char)(dash ? 50  : r * 255.0f);
                buf[idx]=vr; buf[idx+1]=vg; buf[idx+2]=vb;
            }
            else if (type == "concrete") {
                // Light grey with subtle crack-lines
                bool crackH = (y % (h/8) < 2);
                bool crackV = (x % (w/12) < 2);
                float base = crackH || crackV ? 0.45f : 0.72f + n * 0.06f;
                unsigned char v = (unsigned char)(base * 255.0f);
                buf[idx]=v; buf[idx+1]=v; buf[idx+2]=(unsigned char)(v * 0.95f);
            }
            else if (type == "brick") {
                // Red/brown bricks with mortar lines and simple lit windows!
                int bH = h / 8, bW = w / 5;
                int row = y / bH;
                int offsetX = (row % 2) * (bW / 2);
                int col = (x + offsetX) / bW;
                bool mortar = (y % bH < 3) || ((x + offsetX) % bW < 3);
                
                // Add simple pseudo-windows
                bool window = (y % (h/4) > (h/8)) && (x % (w/4) > (w/8));
                
                float r, g, b;
                if (window) {
                    float glow = 0.6f + smoothNoise(nx*10,ny*10)*0.4f;
                    r=glow*0.9f; g=glow*1.0f; b=glow*0.8f;
                } else if (mortar) { 
                    r=0.72f; g=0.70f; b=0.68f; 
                } else {
                    // vary per brick
                    float bv = hash(col, row) * 0.15f;
                    r = 0.72f + bv; g = 0.28f + bv * 0.5f; b = 0.15f;
                    r = std::min(1.0f, r + n * 0.04f);
                }
                buf[idx]=(unsigned char)(r*255); buf[idx+1]=(unsigned char)(g*255); buf[idx+2]=(unsigned char)(b*255);
            }
            else if (type == "wood") {
                // Horizontal grain
                float ring = std::sin((float)y / h * 3.14159f * 16.0f + n * 2.0f) * 0.5f + 0.5f;
                float r = 0.55f + ring * 0.20f;
                float g = 0.32f + ring * 0.12f;
                float b = 0.10f + ring * 0.05f;
                buf[idx]=(unsigned char)(r*255); buf[idx+1]=(unsigned char)(g*255); buf[idx+2]=(unsigned char)(b*255);
            }
            else if (type == "metal") {
                // Brushed silver gradient
                float streak = std::abs(std::sin((float)y / h * 3.14159f * 32.0f));
                float v = 0.55f + streak * 0.25f + n * 0.05f;
                buf[idx]=(unsigned char)(v*255); buf[idx+1]=(unsigned char)(v*255); buf[idx+2]=(unsigned char)((v+0.05f)*255);
            }
            else if (type == "grass") {
                float gn = smoothNoise(nx*2, ny*2) * 0.5f + 0.5f;
                buf[idx]=(unsigned char)(0.18f*255);
                buf[idx+1]=(unsigned char)((0.42f + gn*0.12f)*255);
                buf[idx+2]=(unsigned char)(0.08f*255);
            }
            else {
                // Checkerboard fallback
                bool on = ((x/32) + (y/32)) % 2;
                unsigned char v = on ? 200 : 60;
                buf[idx]=v; buf[idx+1]=v; buf[idx+2]=v;
            }
        }
    }
    uploadTexture(id, buf, w, h);
    return id;
}
