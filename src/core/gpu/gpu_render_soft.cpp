/*
    Copyright 2023-2026 Hydr8gon

    This file is part of 3Beans.

    3Beans is free software: you can redistribute it and/or modify it
    under the terms of the GNU General Public License as published by
    the Free Software Foundation, either version 3 of the License, or
    (at your option) any later version.

    3Beans is distributed in the hope that it will be useful, but
    WITHOUT ANY WARRANTY; without even the implied warranty of
    MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE. See the GNU
    General Public License for more details.

    You should have received a copy of the GNU General Public License
    along with 3Beans. If not, see <https://www.gnu.org/licenses/>.
*/

#include <cmath>
#include <cstring>

#include "../core.h"
#include "gpu_render_soft.h"

const uint8_t GpuRenderSoft::paramCounts[] = { 1, 2, 2, 2, 3, 2, 2, 2, 3, 3 };
SoftColor GpuRenderSoft::zeroColor = { 0.0f, 0.0f, 0.0f, 0.0f };
SoftColor GpuRenderSoft::oneColor = { 1.0f, 1.0f, 1.0f, 1.0f };

template <bool doX> SoftVertex GpuRenderSoft::interpolate(SoftVertex &v1, SoftVertex &v2, float x1, float x, float x2) {
    // Check bounds and calculate an interpolation factor
    if (x <= x1) return v1;
    if (x >= x2) return v2;
    float factor = (x - x1) / (x2 - x1);

    // Interpolate triangle vertex attributes using the factor
    SoftVertex v;
    if (doX) v.x = v1.x + (v2.x - v1.x) * factor;
    v.z = v1.z + (v2.z - v1.z) * factor;
    v.w = v1.w + (v2.w - v1.w) * factor;
    v.r = v1.r + (v2.r - v1.r) * factor;
    v.g = v1.g + (v2.g - v1.g) * factor;
    v.b = v1.b + (v2.b - v1.b) * factor;
    v.a = v1.a + (v2.a - v1.a) * factor;
    v.s0 = v1.s0 + (v2.s0 - v1.s0) * factor;
    v.s1 = v1.s1 + (v2.s1 - v1.s1) * factor;
    v.s2 = v1.s2 + (v2.s2 - v1.s2) * factor;
    v.t0 = v1.t0 + (v2.t0 - v1.t0) * factor;
    v.t1 = v1.t1 + (v2.t1 - v1.t1) * factor;
    v.t2 = v1.t2 + (v2.t2 - v1.t2) * factor;
    v.qx = v1.qx + (v2.qx - v1.qx) * factor;
    v.qy = v1.qy + (v2.qy - v1.qy) * factor;
    v.qz = v1.qz + (v2.qz - v1.qz) * factor;
    v.qw = v1.qw + (v2.qw - v1.qw) * factor;
    v.vx = v1.vx + (v2.vx - v1.vx) * factor;
    v.vy = v1.vy + (v2.vy - v1.vy) * factor;
    v.vz = v1.vz + (v2.vz - v1.vz) * factor;
    return v;
}

SoftVertex GpuRenderSoft::intersect(SoftVertex &v1, SoftVertex &v2, float x1, float x2) {
    // Calculate the intersection of two vertices at a clipping bound
    SoftVertex v;
    float c1 = x1 + v1.w, c2 = x2 + v2.w;
    float c3 = 1.0f / (c2 - c1);
    v.x = (v1.x * c2 - v2.x * c1) * c3;
    v.y = (v1.y * c2 - v2.y * c1) * c3;
    v.z = (v1.z * c2 - v2.z * c1) * c3;
    v.w = (v1.w * c2 - v2.w * c1) * c3;
    v.r = (v1.r * c2 - v2.r * c1) * c3;
    v.g = (v1.g * c2 - v2.g * c1) * c3;
    v.b = (v1.b * c2 - v2.b * c1) * c3;
    v.a = (v1.a * c2 - v2.a * c1) * c3;
    v.s0 = (v1.s0 * c2 - v2.s0 * c1) * c3;
    v.s1 = (v1.s1 * c2 - v2.s1 * c1) * c3;
    v.s2 = (v1.s2 * c2 - v2.s2 * c1) * c3;
    v.t0 = (v1.t0 * c2 - v2.t0 * c1) * c3;
    v.t1 = (v1.t1 * c2 - v2.t1 * c1) * c3;
    v.t2 = (v1.t2 * c2 - v2.t2 * c1) * c3;
    v.qx = (v1.qx * c2 - v2.qx * c1) * c3;
    v.qy = (v1.qy * c2 - v2.qy * c1) * c3;
    v.qz = (v1.qz * c2 - v2.qz * c1) * c3;
    v.qw = (v1.qw * c2 - v2.qw * c1) * c3;
    v.vx = (v1.vx * c2 - v2.vx * c1) * c3;
    v.vy = (v1.vy * c2 - v2.vy * c1) * c3;
    v.vz = (v1.vz * c2 - v2.vz * c1) * c3;
    return v;
}

int32_t GpuRenderSoft::procTexCoord(int32_t c, uint16_t size, TexWrap wrap) {
    // Use the raw coordinate if within texture bounds
    if (uint32_t(c) < size) return c;

    // Handle texture wrapping explicitly for each side based on mode
    if (c < 0) { // Negative
        switch (wrap) {
            case WRAP_CLAMP: return 0;
            case WRAP_BORDER: return -1;
            case WRAP_REPEAT: return c + (~c / size + 1) * size;
            case WRAP_MIRROR: return ((c += (~c / (size * 2) + 1) * (size * 2)) < size) ? c : (size * 2 + ~c);
        }
    }
    else { // Positive
        switch (wrap) {
            case WRAP_CLAMP: return size - 1;
            case WRAP_BORDER: return -1;
            case WRAP_REPEAT: return c % size;
            case WRAP_MIRROR: return ((c %= size * 2) < size) ? c : (size * 2 + ~c);
        }
    }
}

void GpuRenderSoft::normalize(float &x, float &y, float &z) {
    // Normalize a 3-component vector
    float n = sqrt(x * x + y * y + z * z);
    x /= n, y /= n, z /= n;
}

float GpuRenderSoft::readLut(float (*lut)[2], float *inp, int i) {
    // Read from a lookup table with interpolation and scaling
    float idx = (lutAbsFlags[i] ? abs(inp[lutInputs[i]]) : inp[lutInputs[i]]) * 0x7F + 0x80;
    float *val = lut[int(idx) & 0xFF];
    return (val[0] + val[1] * (idx - int(idx))) * lutScales[i];
}

uint8_t GpuRenderSoft::stencilOp(uint8_t value, StenOper oper) {
    // Adjust a stencil value based on the given operation
    switch (oper) {
        case STEN_KEEP: return value;
        case STEN_ZERO: return 0;
        case STEN_REPLACE: return stencilValue & stencilMasks[0];
        case STEN_INCR: return std::min(0xFF, int(value) + 1) & stencilMasks[0];
        case STEN_DECR: return std::max(0x00, int(value) - 1) & stencilMasks[0];
        case STEN_INVERT: return ~value & stencilMasks[0];
        case STEN_INCWR: return (value + 1) & stencilMasks[0];
        case STEN_DECWR: return (value - 1) & stencilMasks[0];
    }
}

void GpuRenderSoft::invalidateTexels(int i) {
    // Increment a tag to invalidate texels and eventually reset to prevent overflow
    texelTags[i] = ++maxTags[i];
    if (texelTags[i] < 0x80000000) return;
    memset(texelCache[i], 0, sizeof(texelCache[0]));
    texelTags[i] = maxTags[i] = 1;
}

void GpuRenderSoft::updateTexel(int i, float s, float t) {
    // Use the nearest texel directly if linear filtering is disabled
    if (!texFilters[i]) {
        texColors[i] = getRawTexel(i, s * texWidths[i], t * texHeights[i]);
        return;
    }

    // Determine coordinates for the 4 closest texels to a point
    s = s * texWidths[i] - 0.5f;
    t = t * texHeights[i] - 0.5f;
    float u = abs(s), v = abs(t);
    int32_t u0 = int32_t(u), u1 = u0 + 1;
    int32_t v0 = int32_t(v), v1 = v0 + 1;
    u -= u0, v -= v0;
    if (s < 0.0f) u0 = -u0, u1 = -u1;
    if (t < 0.0f) v0 = -v0, v1 = -v1;

    // Sample all four texels
    SoftColor &c00 = getRawTexel(i, u0, v0);
    SoftColor &c01 = getRawTexel(i, u0, v1);
    SoftColor &c10 = getRawTexel(i, u1, v0);
    SoftColor &c11 = getRawTexel(i, u1, v1);

    // Calculate weights for each texel
    float iu = 1.0f - u, iv = 1.0f - v;
    float w00 = iu * iv;
    float w01 = iu * v;
    float w10 = u * iv;
    float w11 = u * v;

    // Blend the texels to produce a final color
    texColors[i].r = c00.r * w00 + c01.r * w01 + c10.r * w10 + c11.r * w11;
    texColors[i].g = c00.g * w00 + c01.g * w01 + c10.g * w10 + c11.g * w11;
    texColors[i].b = c00.b * w00 + c01.b * w01 + c10.b * w10 + c11.b * w11;
    texColors[i].a = c00.a * w00 + c01.a * w01 + c10.a * w10 + c11.a * w11;
}

SoftColor &GpuRenderSoft::getRawTexel(int i, int32_t u, int32_t v) {
    // Process texture coordinates and handle special cases like border color
    if (!texWidths[i] || !texHeights[i]) return zeroColor;
    u = procTexCoord(u, texWidths[i], texWrapS[i]);
    v = procTexCoord(v, texHeights[i], texWrapT[i]);
    if (u < 0 || v < 0) return texBorders[i];

    // Get an entry in the texel cache, and a tag adjusted for wraparound
    TexelCache &cache = texelCache[i][v & 0x7F][u & 0x7F];
    uint32_t tag = texelTags[i] + (v >> 7) * 16 + (u >> 7);
    if (tag > maxTags[i]) maxTags[i] = tag;

    // Skip decoding the texel if already cached, or prepare to cache it
    SoftColor &color = cache.texel;
    if (cache.tag == tag) return color;
    cache.tag = tag;

    // Convert the texture coordinates to a swizzled memory offset
    v = texHeights[i] - v - 1;
    uint32_t value, ofs = (u & 0x1) | ((u << 1) & 0x4) | ((u << 2) & 0x10);
    ofs |= ((v << 1) & 0x2) | ((v << 2) & 0x8) | ((v << 3) & 0x20);
    ofs += ((v & ~0x7) * texWidths[i]) + ((u & ~0x7) << 3);

    // Read a texel and convert it to floats based on format
    switch (texFmts[i]) {
    case TEX_RGBA8:
        value = core.memory.read<uint32_t>(ARM11, texAddrs[i] + ofs * 4);
        color.r = float((value >> 24) & 0xFF) / 0xFF;
        color.g = float((value >> 16) & 0xFF) / 0xFF;
        color.b = float((value >> 8) & 0xFF) / 0xFF;
        color.a = float((value >> 0) & 0xFF) / 0xFF;
        return color;
    case TEX_RGB8:
        color.r = float(core.memory.read<uint8_t>(ARM11, texAddrs[i] + ofs * 3 + 2)) / 0xFF;
        color.g = float(core.memory.read<uint8_t>(ARM11, texAddrs[i] + ofs * 3 + 1)) / 0xFF;
        color.b = float(core.memory.read<uint8_t>(ARM11, texAddrs[i] + ofs * 3 + 0)) / 0xFF;
        color.a = 1.0f;
        return color;
    case TEX_RGB5A1:
        value = core.memory.read<uint16_t>(ARM11, texAddrs[i] + ofs * 2);
        color.r = float((value >> 11) & 0x1F) / 0x1F;
        color.g = float((value >> 6) & 0x1F) / 0x1F;
        color.b = float((value >> 1) & 0x1F) / 0x1F;
        color.a = (value & BIT(0)) ? 1.0f : 0.0f;
        return color;
    case TEX_RGB565:
        value = core.memory.read<uint16_t>(ARM11, texAddrs[i] + ofs * 2);
        color.r = float((value >> 11) & 0x1F) / 0x1F;
        color.g = float((value >> 5) & 0x3F) / 0x3F;
        color.b = float((value >> 0) & 0x1F) / 0x1F;
        color.a = 1.0f;
        return color;
    case TEX_RGBA4:
        value = core.memory.read<uint16_t>(ARM11, texAddrs[i] + ofs * 2);
        color.r = float((value >> 12) & 0xF) / 0xF;
        color.g = float((value >> 8) & 0xF) / 0xF;
        color.b = float((value >> 4) & 0xF) / 0xF;
        color.a = float((value >> 0) & 0xF) / 0xF;
        return color;
    case TEX_LA8:
        value = core.memory.read<uint16_t>(ARM11, texAddrs[i] + ofs * 2);
        color.r = color.g = color.b = float((value >> 8) & 0xFF) / 0xFF;
        color.a = float((value >> 0) & 0xFF) / 0xFF;
        return color;
    case TEX_RG8:
        value = core.memory.read<uint16_t>(ARM11, texAddrs[i] + ofs * 2);
        color.r = float((value >> 8) & 0xFF) / 0xFF;
        color.g = float((value >> 0) & 0xFF) / 0xFF;
        color.b = 0.0f, color.a = 1.0f;
        return color;
    case TEX_L8:
        color.r = color.g = color.b =
            float(core.memory.read<uint8_t>(ARM11, texAddrs[i] + ofs)) / 0xFF;
        color.a = 1.0f;
        return color;
    case TEX_A8:
        color.r = color.g = color.b = 0.0f;
        color.a = float(core.memory.read<uint8_t>(ARM11, texAddrs[i] + ofs)) / 0xFF;
        return color;
    case TEX_LA4:
        value = core.memory.read<uint8_t>(ARM11, texAddrs[i] + ofs);
        color.r = color.g = color.b = float((value >> 4) & 0xF) / 0xF;
        color.a = float((value >> 0) & 0xF) / 0xF;
        return color;
    case TEX_L4:
        value = core.memory.read<uint8_t>(ARM11, texAddrs[i] + ofs / 2);
        color.r = color.g = color.b = float((value >> ((ofs & 0x1) * 4)) & 0xF) / 0xF;
        color.a = 1.0f;
        return color;
    case TEX_A4:
        value = core.memory.read<uint8_t>(ARM11, texAddrs[i] + ofs / 2);
        color.r = color.g = color.b = 0.0f;
        color.a = float((value >> ((ofs & 0x1) * 4)) & 0xF) / 0xF;
        return color;
    case TEX_UNK:
        color = oneColor;
        return color;

    case TEX_ETC1: case TEX_ETC1A4:
        // Adjust the offset for 4x4 ETC1 tiles and read alpha if provided
        uint8_t idx = (u & 0x3) * 4 + (v & 0x3);
        if (texFmts[i] == TEX_ETC1A4) {
            ofs = (ofs & ~0xF) + 8;
            value = core.memory.read<uint8_t>(ARM11, texAddrs[i] + ofs - 8 + idx / 2);
            color.a = float((value >> ((idx & 0x1) * 4)) & 0xF) / 0xF;
        }
        else {
            ofs = (ofs & ~0xF) >> 1;
            color.a = 1.0f;
        }

        // Decode an ETC1 texel based on the block it falls in and the base color mode
        int32_t val1 = core.memory.read<uint32_t>(ARM11, texAddrs[i] + ofs + 0);
        int32_t val2 = core.memory.read<uint32_t>(ARM11, texAddrs[i] + ofs + 4);
        if ((((val2 & BIT(0)) ? v : u) & 0x3) < 2) { // Block 1
            int16_t tbl = etc1Tables[(val2 >> 5) & 0x7][((val1 >> (idx + 15)) & 0x2) | ((val1 >> idx) & 0x1)];
            if (val2 & BIT(1)) { // Differential
                color.r = float(((val2 >> 27) & 0x1F) * 0x21 / 4 + tbl);
                color.g = float(((val2 >> 19) & 0x1F) * 0x21 / 4 + tbl);
                color.b = float(((val2 >> 11) & 0x1F) * 0x21 / 4 + tbl);
            }
            else { // Individual
                color.r = float(((val2 >> 28) & 0xF) * 0x11 + tbl);
                color.g = float(((val2 >> 20) & 0xF) * 0x11 + tbl);
                color.b = float(((val2 >> 12) & 0xF) * 0x11 + tbl);
            }
        }
        else { // Block 2
            int16_t tbl = etc1Tables[(val2 >> 2) & 0x7][((val1 >> (idx + 15)) & 0x2) | ((val1 >> idx) & 0x1)];
            if (val2 & BIT(1)) { // Differential
                color.r = float((((val2 >> 27) & 0x1F) + (int8_t(val2 >> 19) >> 5)) * 0x21 / 4 + tbl);
                color.g = float((((val2 >> 19) & 0x1F) + (int8_t(val2 >> 11) >> 5)) * 0x21 / 4 + tbl);
                color.b = float((((val2 >> 11) & 0x1F) + (int8_t(val2 >> 3) >> 5)) * 0x21 / 4 + tbl);
            }
            else { // Individual
                color.r = float(((val2 >> 24) & 0xF) * 0x11 + tbl);
                color.g = float(((val2 >> 16) & 0xF) * 0x11 + tbl);
                color.b = float(((val2 >> 8) & 0xF) * 0x11 + tbl);
            }
        }

        // Normalize and clamp the final color values
        color.r = std::min(1.0f, std::max(0.0f, color.r / 255));
        color.g = std::min(1.0f, std::max(0.0f, color.g / 255));
        color.b = std::min(1.0f, std::max(0.0f, color.b / 255));
        return color;
    }
}

void GpuRenderSoft::updateFrag(float qx, float qy, float qz, float qw, float vx, float vy, float vz, float z) {
    // Extract a normal vector from the quaternion
    float nx = 2.0f * (qx * qz + qy * qw);
    float ny = 2.0f * (qy * qz - qx * qw);
    float nz = qz * qz + qw * qw - qx * qx - qy * qy;
    normalize(nx, ny, nz);

    // Normalize the view vector and set base colors
    float vnx = vx, vny = vy, vnz = vz;
    normalize(vnx, vny, vnz);
    float c[2][4] = {{ baseAmbient[0], baseAmbient[1], baseAmbient[2] }};

    // Loop through enabled lights and process them
    for (SoftLight **light = &lightMap[0]; *light != nullptr; light++) {
        uint32_t i = (uintptr_t(*light) - uintptr_t(&lights[0])) / sizeof(SoftLight);
        SoftLight &l = **light;

        // Get normalized vectors, with positional lights adjusted by view
        float lx = l.x + (l.direction ? 0.0f : vx);
        float ly = l.y + (l.direction ? 0.0f : vy);
        float lz = l.z + (l.direction ? 0.0f : vz);
        float hx = lx + vx, hy = ly + vy, hz = lz + vz;
        float px = l.px, py = l.py, pz = l.pz;
        normalize(lx, ly, lz);
        normalize(hx, hy, hz);
        normalize(px, py, pz);

        // Calculate dot products of vectors used as inputs for LUTs
        float nh = nx * hx + ny * hy + nz * hz;
        float vh = vnx * hx + vny * hy + vnz * hz;
        float nv = nx * vnx + ny * vny + nz * vnz;
        float ln = lx * nx + ly * ny + lz * nz;
        float lp = -lx * px + -ly * py + -lz * pz;
        float cp = 0.0f; // TODO: implement this
        float inp[] = { nh, vh, nv, ln, lp, cp, 0.0f };

        // Read values from each LUT using the inputs if enabled
        float d0 = (lutMask & BIT(LUT_D0)) ? readLut(lutD0, inp, 0) : 1.0f;
        float d1 = (lutMask & BIT(LUT_D1)) ? readLut(lutD1, inp, 1) : 1.0f;
        float sp = (lutMask & BIT(LUT_SP0 + i)) ? readLut(lutSp[i], inp, 2) : 1.0f;
        float fr = (lutMask & BIT(LUT_FR)) ? readLut(lutFr, inp, 3) : 1.0f;
        float rr = (lutMask & BIT(LUT_RR)) ? readLut(lutRr, inp, 6) : 1.0f;
        float rg = (lutMask & BIT(LUT_RG)) ? readLut(lutRg, inp, 5) : rr;
        float rb = (lutMask & BIT(LUT_RB)) ? readLut(lutRb, inp, 4) : rr;
        float r[3] = { rr, rg, rb };

        // Apply distance attenuation with its unique LUT input if enabled
        if (lutMask & BIT(LUT_DA0 + i)) {
            float atn = std::min(1.0f, std::max(0.0f, l.atnBias + z * l.atnScale)) * 0xFF;
            float *val = lutDa[i][int(atn) & 0xFF];
            sp *= val[0] + val[1] * (atn - int(atn));
        }

        // Add the light components for each RGB value
        float diff = (l.twoSided || ln > 0.0f) ? abs(ln) : 0.0f;
        for (int j = 0; j < 3; j++) {
            c[0][j] += sp * (l.ambient[j] + l.diffuse[j] * diff);
            c[1][j] += sp * (l.specular0[j] * d0 + l.specular1[j] * d1 * r[j]);
        }

        // Add the alpha components
        c[0][3] += fr;
        c[1][3] += fr;
    }

    // Clamp and output the final color values
    for (int i = 0; i < 2; i++) {
        for (int j = 0; j < 4; j++)
            c[i][j] = std::min(1.0f, std::max(0.0f, c[i][j]));
        fragColors[i] = { c[i][0], c[i][1], c[i][2], c[i][3] };
    }
}

void GpuRenderSoft::updateCombine(SoftVertex &v) {
    // Update the per-pixel color sources that are used
    if (paramMask & BIT(COMB_PRIM)) primColor = { v.r / v.w, v.g / v.w, v.b / v.w, v.a / v.w };
    if (paramMask & BIT(COMB_TEX0)) updateTexel(0, v.s0 / v.w, v.t0 / v.w);
    if (paramMask & BIT(COMB_TEX1)) updateTexel(1, v.s1 / v.w, v.t1 / v.w);
    if (paramMask & BIT(COMB_TEX2)) updateTexel(2, v.s2 / v.w, v.t2 / v.w);
    if (paramMask & (BIT(COMB_FRAG0) | BIT(COMB_FRAG1)))
        updateFrag(v.qx / v.w, v.qy / v.w, v.qz / v.w, v.qw / v.w, v.vx / v.w, v.vy / v.w, v.vz / v.w, v.z);

    // Execute the cached texture combiner opcode list
    for (int i = 0; i < combCache.size(); i++)
        (this->*combCache[i].func)(combCache[i]);
}

CombParam GpuRenderSoft::cacheParam(int i, int j) {
    // Mark a combiner parameter source so it will update
    paramMask |= BIT(combSrcs[i][j]);
    SoftColor *color;

    // Get a pointer to the parameter source's color
    switch (combSrcs[i][j]) {
        case COMB_PRIM: color = &primColor; break;
        case COMB_TEX0: color = &texColors[0]; break;
        case COMB_TEX1: color = &texColors[1]; break;
        case COMB_TEX2: color = &texColors[2]; break;
        case COMB_CONST: color = &combColors[i]; break;
        case COMB_FRAG0: color = &fragColors[0]; break;
        case COMB_FRAG1: color = &fragColors[1]; break;
        case COMB_TEX3: color = &oneColor; break;
        default: color = &zeroColor; break;

    case COMB_PREV:
        // Read zeros if there's no previous combiner
        if (i == 0) {
            color = &zeroColor;
            break;
        }

        // Cache the previous RGB or alpha combiner and have it computed first
        ((combOpers[i][j] & ~0x1) != OPER_SRCA) ? cacheCombRgb(i - 1) : cacheCombA(i - 1);
        color = &prevBuffer[i - 1];
        break;

    case COMB_PRVBUF:
        if ((combOpers[i][j] & ~0x1) != OPER_SRCA) { // RGB
            // Check which RGB combiner should be buffered at this stage
            int idx = std::min(3, i - 2);
            while (idx >= 0 && !(combBufMask & BIT(idx))) idx--;

            // Read the buffer color if nothing replaced it
            if (idx < 0) {
                color = &combBufColor;
                break;
            }

            // Cache the buffered combiner and have it computed first
            cacheCombRgb(idx);
            color = &prevBuffer[idx];
        }
        else { // Alpha
            // Check which alpha combiner should be buffered at this stage
            int idx = std::min(3, i - 2);
            while (idx >= 0 && !(combBufMask & BIT(idx + 4))) idx--;

            // Read the buffer color if nothing replaced it
            if (idx < 0) {
                color = &combBufColor;
                break;
            }

            // Cache the buffered combiner and have it computed first
            cacheCombA(idx);
            color = &prevBuffer[idx];
        }
        break;
    }

    // Cache the parameter's components based on operand type
    CombParam param;
    switch (CombOper oper = combOpers[i][j]) {
    default:
        param.r = &color->r, param.g = &color->g, param.b = &color->b, param.a = &color->a;
        param.inverse = (oper == OPER_1MSRC);
        return param;
    case OPER_SRCA: case OPER_1MSRCA:
        param.r = param.g = param.b = param.a = &color->a;
        param.inverse = (oper == OPER_1MSRCA);
        return param;
    case OPER_SRCR: case OPER_1MSRCR:
        param.r = param.g = param.b = param.a = &color->r;
        param.inverse = (oper == OPER_1MSRCR);
        return param;
    case OPER_SRCG: case OPER_1MSRCG:
        param.r = param.g = param.b = param.a = &color->g;
        param.inverse = (oper == OPER_1MSRCG);
        return param;
    case OPER_SRCB: case OPER_1MSRCB:
        param.r = param.g = param.b = param.a = &color->b;
        param.inverse = (oper == OPER_1MSRCB);
        return param;
    }
}

void GpuRenderSoft::cacheCombRgb(int i) {
    // Do nothing if an RGB combiner is already cached
    if (combMask & BIT(i)) return;
    CombOpcode opcode;

    // Cache the RGB combiner's parameters and build a function index
    int funcIdx = 0;
    for (int j = 0; j < paramCounts[combModes[i][0]]; j++) {
        opcode.params[j] = cacheParam(i, j);
        funcIdx |= opcode.params[j].inverse << j;
    }

    // Define function tables for each RGB combiner mode
    static void (GpuRenderSoft::*replaceFuncs[])(CombOpcode&) = {
        &GpuRenderSoft::combRgbReplace<false>, &GpuRenderSoft::combRgbReplace<true>
    };
    static void (GpuRenderSoft::*modFuncs[])(CombOpcode&) = {
        &GpuRenderSoft::combRgbMod<false, false>, &GpuRenderSoft::combRgbMod<true, false>,
        &GpuRenderSoft::combRgbMod<false, true>, &GpuRenderSoft::combRgbMod<true, true>
    };
    static void (GpuRenderSoft::*addFuncs[])(CombOpcode&) = {
        &GpuRenderSoft::combRgbAdd<false, false>, &GpuRenderSoft::combRgbAdd<true, false>,
        &GpuRenderSoft::combRgbAdd<false, true>, &GpuRenderSoft::combRgbAdd<true, true>
    };
    static void (GpuRenderSoft::*addsFuncs[])(CombOpcode&) = {
        &GpuRenderSoft::combRgbAdds<false, false>, &GpuRenderSoft::combRgbAdds<true, false>,
        &GpuRenderSoft::combRgbAdds<false, true>, &GpuRenderSoft::combRgbAdds<true, true>
    };
    static void (GpuRenderSoft::*interpFuncs[])(CombOpcode&) = {
        &GpuRenderSoft::combRgbInterp<false, false, false>, &GpuRenderSoft::combRgbInterp<true, false, false>,
        &GpuRenderSoft::combRgbInterp<false, true, false>, &GpuRenderSoft::combRgbInterp<true, true, false>,
        &GpuRenderSoft::combRgbInterp<false, false, true>, &GpuRenderSoft::combRgbInterp<true, false, true>,
        &GpuRenderSoft::combRgbInterp<false, true, true>, &GpuRenderSoft::combRgbInterp<true, true, true>
    };
    static void (GpuRenderSoft::*subFuncs[])(CombOpcode&) = {
        &GpuRenderSoft::combRgbSub<false, false>, &GpuRenderSoft::combRgbSub<true, false>,
        &GpuRenderSoft::combRgbSub<false, true>, &GpuRenderSoft::combRgbSub<true, true>
    };
    static void (GpuRenderSoft::*dot3Funcs[])(CombOpcode&) = {
        &GpuRenderSoft::combRgbDot3<false, false>, &GpuRenderSoft::combRgbDot3<true, false>,
        &GpuRenderSoft::combRgbDot3<false, true>, &GpuRenderSoft::combRgbDot3<true, true>
    };
    static void (GpuRenderSoft::*muladdFuncs[])(CombOpcode&) = {
        &GpuRenderSoft::combRgbMuladd<false, false, false>, &GpuRenderSoft::combRgbMuladd<true, false, false>,
        &GpuRenderSoft::combRgbMuladd<false, true, false>, &GpuRenderSoft::combRgbMuladd<true, true, false>,
        &GpuRenderSoft::combRgbMuladd<false, false, true>, &GpuRenderSoft::combRgbMuladd<true, false, true>,
        &GpuRenderSoft::combRgbMuladd<false, true, true>, &GpuRenderSoft::combRgbMuladd<true, true, true>
    };
    static void (GpuRenderSoft::*addmulFuncs[])(CombOpcode&) = {
        &GpuRenderSoft::combRgbAddmul<false, false, false>, &GpuRenderSoft::combRgbAddmul<true, false, false>,
        &GpuRenderSoft::combRgbAddmul<false, true, false>, &GpuRenderSoft::combRgbAddmul<true, true, false>,
        &GpuRenderSoft::combRgbAddmul<false, false, true>, &GpuRenderSoft::combRgbAddmul<true, false, true>,
        &GpuRenderSoft::combRgbAddmul<false, true, true>, &GpuRenderSoft::combRgbAddmul<true, true, true>
    };

    // Cache an opcode function pointer for the RGB combiner
    switch (combModes[i][0]) {
        case MODE_REPLACE: opcode.func = replaceFuncs[funcIdx]; break;
        case MODE_MOD: opcode.func = modFuncs[funcIdx]; break;
        case MODE_ADD: opcode.func = addFuncs[funcIdx]; break;
        case MODE_ADDS: opcode.func = addsFuncs[funcIdx]; break;
        case MODE_INTERP: opcode.func = interpFuncs[funcIdx]; break;
        case MODE_SUB: opcode.func = subFuncs[funcIdx]; break;
        case MODE_DOT3: case MODE_DOT3A: opcode.func = dot3Funcs[funcIdx]; break;
        case MODE_MULADD: opcode.func = muladdFuncs[funcIdx]; break;
        case MODE_ADDMUL: opcode.func = addmulFuncs[funcIdx]; break;
        default: opcode.func = &GpuRenderSoft::combRgbUnk; break;
    }

    // Add the combiner to the opcode list and mark it as done
    opcode.out = &prevBuffer[i];
    combCache.push_back(opcode);
    combMask |= BIT(i);
}

void GpuRenderSoft::cacheCombA(int i) {
    // Do nothing if an alpha combiner is already cached
    if (combMask & BIT(i + 8)) return;
    CombOpcode opcode;

    // Cache the alpha combiner's parameters and build a function index
    int funcId = 0;
    for (int j = 0; j < paramCounts[combModes[i][1]]; j++) {
        opcode.params[j] = cacheParam(i, j + 3);
        funcId |= opcode.params[j].inverse << j;
    }

    // Define function tables for each alpha combiner mode
    static void (GpuRenderSoft::*replaceFuncs[])(CombOpcode&) = {
        &GpuRenderSoft::combAReplace<false>, &GpuRenderSoft::combAReplace<true>
    };
    static void (GpuRenderSoft::*modFuncs[])(CombOpcode&) = {
        &GpuRenderSoft::combAMod<false, false>, &GpuRenderSoft::combAMod<true, false>,
        &GpuRenderSoft::combAMod<false, true>, &GpuRenderSoft::combAMod<true, true>
    };
    static void (GpuRenderSoft::*addFuncs[])(CombOpcode&) = {
        &GpuRenderSoft::combAAdd<false, false>, &GpuRenderSoft::combAAdd<true, false>,
        &GpuRenderSoft::combAAdd<false, true>, &GpuRenderSoft::combAAdd<true, true>
    };
    static void (GpuRenderSoft::*addsFuncs[])(CombOpcode&) = {
        &GpuRenderSoft::combAAdds<false, false>, &GpuRenderSoft::combAAdds<true, false>,
        &GpuRenderSoft::combAAdds<false, true>, &GpuRenderSoft::combAAdds<true, true>
    };
    static void (GpuRenderSoft::*interpFuncs[])(CombOpcode&) = {
        &GpuRenderSoft::combAInterp<false, false, false>, &GpuRenderSoft::combAInterp<true, false, false>,
        &GpuRenderSoft::combAInterp<false, true, false>, &GpuRenderSoft::combAInterp<true, true, false>,
        &GpuRenderSoft::combAInterp<false, false, true>, &GpuRenderSoft::combAInterp<true, false, true>,
        &GpuRenderSoft::combAInterp<false, true, true>, &GpuRenderSoft::combAInterp<true, true, true>
    };
    static void (GpuRenderSoft::*subFuncs[])(CombOpcode&) = {
        &GpuRenderSoft::combASub<false, false>, &GpuRenderSoft::combASub<true, false>,
        &GpuRenderSoft::combASub<false, true>, &GpuRenderSoft::combASub<true, true>
    };
    static void (GpuRenderSoft::*dot3Funcs[])(CombOpcode&) = {
        &GpuRenderSoft::combADot3<false, false>, &GpuRenderSoft::combADot3<true, false>,
        &GpuRenderSoft::combADot3<false, true>, &GpuRenderSoft::combADot3<true, true>
    };
    static void (GpuRenderSoft::*muladdFuncs[])(CombOpcode&) = {
        &GpuRenderSoft::combAMuladd<false, false, false>, &GpuRenderSoft::combAMuladd<true, false, false>,
        &GpuRenderSoft::combAMuladd<false, true, false>, &GpuRenderSoft::combAMuladd<true, true, false>,
        &GpuRenderSoft::combAMuladd<false, false, true>, &GpuRenderSoft::combAMuladd<true, false, true>,
        &GpuRenderSoft::combAMuladd<false, true, true>, &GpuRenderSoft::combAMuladd<true, true, true>
    };
    static void (GpuRenderSoft::*addmulFuncs[])(CombOpcode&) = {
        &GpuRenderSoft::combAAddmul<false, false, false>, &GpuRenderSoft::combAAddmul<true, false, false>,
        &GpuRenderSoft::combAAddmul<false, true, false>, &GpuRenderSoft::combAAddmul<true, true, false>,
        &GpuRenderSoft::combAAddmul<false, false, true>, &GpuRenderSoft::combAAddmul<true, false, true>,
        &GpuRenderSoft::combAAddmul<false, true, true>, &GpuRenderSoft::combAAddmul<true, true, true>
    };

    // Cache an opcode function pointer for the alpha combiner
    switch (combModes[i][1]) {
        case MODE_REPLACE: opcode.func = replaceFuncs[funcId]; break;
        case MODE_MOD: opcode.func = modFuncs[funcId]; break;
        case MODE_ADD: opcode.func = addFuncs[funcId]; break;
        case MODE_ADDS: opcode.func = addsFuncs[funcId]; break;
        case MODE_INTERP: opcode.func = interpFuncs[funcId]; break;
        case MODE_SUB: opcode.func = subFuncs[funcId]; break;
        case MODE_DOT3A: opcode.func = dot3Funcs[funcId]; break;
        case MODE_MULADD: opcode.func = muladdFuncs[funcId]; break;
        case MODE_ADDMUL: opcode.func = addmulFuncs[funcId]; break;
        default: opcode.func = &GpuRenderSoft::combAUnk; break;
    }

    // Add the combiner to the opcode list and mark it as done
    opcode.out = &prevBuffer[i];
    combCache.push_back(opcode);
    combMask |= BIT(i + 8);
}

template <bool inv0> void GpuRenderSoft::combRgbReplace(CombOpcode &op) {
    // Perform an RGB combiner replace operation, assuming it stays within range
    CombParam &p0 = op.params[0];
    op.out->r = inv0 ? 1.0f - *p0.r : *p0.r;
    op.out->g = inv0 ? 1.0f - *p0.g : *p0.g;
    op.out->b = inv0 ? 1.0f - *p0.b : *p0.b;
}

template <bool inv0, bool inv1> void GpuRenderSoft::combRgbMod(CombOpcode &op) {
    // Perform an RGB combiner modulate operation, assuming it stays within range
    CombParam &p0 = op.params[0], &p1 = op.params[1];
    float r0 = inv0 ? 1.0f - *p0.r : *p0.r, g0 = inv0 ? 1.0f - *p0.g : *p0.g, b0 = inv0 ? 1.0f - *p0.b : *p0.b;
    float r1 = inv1 ? 1.0f - *p1.r : *p1.r, g1 = inv1 ? 1.0f - *p1.g : *p1.g, b1 = inv1 ? 1.0f - *p1.b : *p1.b;
    op.out->r = r0 * r1;
    op.out->g = g0 * g1;
    op.out->b = b0 * b1;
}

template <bool inv0, bool inv1> void GpuRenderSoft::combRgbAdd(CombOpcode &op) {
    // Perform an RGB combiner add operation, and clamp to stay within range
    CombParam &p0 = op.params[0], &p1 = op.params[1];
    float r0 = inv0 ? 1.0f - *p0.r : *p0.r, g0 = inv0 ? 1.0f - *p0.g : *p0.g, b0 = inv0 ? 1.0f - *p0.b : *p0.b;
    float r1 = inv1 ? 1.0f - *p1.r : *p1.r, g1 = inv1 ? 1.0f - *p1.g : *p1.g, b1 = inv1 ? 1.0f - *p1.b : *p1.b;
    op.out->r = std::min(1.0f, std::max(0.0f, r0 + r1));
    op.out->g = std::min(1.0f, std::max(0.0f, g0 + g1));
    op.out->b = std::min(1.0f, std::max(0.0f, b0 + b1));
}

template <bool inv0, bool inv1> void GpuRenderSoft::combRgbAdds(CombOpcode &op) {
    // Perform an RGB combiner signed add operation, and clamp to stay within range
    CombParam &p0 = op.params[0], &p1 = op.params[1];
    float r0 = inv0 ? 1.0f - *p0.r : *p0.r, g0 = inv0 ? 1.0f - *p0.g : *p0.g, b0 = inv0 ? 1.0f - *p0.b : *p0.b;
    float r1 = inv1 ? 1.0f - *p1.r : *p1.r, g1 = inv1 ? 1.0f - *p1.g : *p1.g, b1 = inv1 ? 1.0f - *p1.b : *p1.b;
    op.out->r = std::min(1.0f, std::max(0.0f, r0 + r1 - 0.5f));
    op.out->g = std::min(1.0f, std::max(0.0f, g0 + g1 - 0.5f));
    op.out->b = std::min(1.0f, std::max(0.0f, b0 + b1 - 0.5f));
}

template <bool inv0, bool inv1, bool inv2> void GpuRenderSoft::combRgbInterp(CombOpcode &op) {
    // Perform an RGB combiner interpolate operation, assuming it stays within range
    CombParam &p0 = op.params[0], &p1 = op.params[1], &p2 = op.params[2];
    float r0 = inv0 ? 1.0f - *p0.r : *p0.r, g0 = inv0 ? 1.0f - *p0.g : *p0.g, b0 = inv0 ? 1.0f - *p0.b : *p0.b;
    float r1 = inv1 ? 1.0f - *p1.r : *p1.r, g1 = inv1 ? 1.0f - *p1.g : *p1.g, b1 = inv1 ? 1.0f - *p1.b : *p1.b;
    float r2 = inv2 ? 1.0f - *p2.r : *p2.r, g2 = inv2 ? 1.0f - *p2.g : *p2.g, b2 = inv2 ? 1.0f - *p2.b : *p2.b;
    op.out->r = r0 * r2 + r1 * (1.0f - r2);
    op.out->g = g0 * g2 + g1 * (1.0f - g2);
    op.out->b = b0 * b2 + b1 * (1.0f - b2);
}

template <bool inv0, bool inv1> void GpuRenderSoft::combRgbSub(CombOpcode &op) {
    // Perform an RGB combiner subtract operation, and clamp to stay within range
    CombParam &p0 = op.params[0], &p1 = op.params[1];
    float r0 = inv0 ? 1.0f - *p0.r : *p0.r, g0 = inv0 ? 1.0f - *p0.g : *p0.g, b0 = inv0 ? 1.0f - *p0.b : *p0.b;
    float r1 = inv1 ? 1.0f - *p1.r : *p1.r, g1 = inv1 ? 1.0f - *p1.g : *p1.g, b1 = inv1 ? 1.0f - *p1.b : *p1.b;
    op.out->r = std::min(1.0f, std::max(0.0f, r0 - r1));
    op.out->g = std::min(1.0f, std::max(0.0f, g0 - g1));
    op.out->b = std::min(1.0f, std::max(0.0f, b0 - b1));
}

template <bool inv0, bool inv1> void GpuRenderSoft::combRgbDot3(CombOpcode &op) {
    // Perform an RGB combiner dot-3 operation, and clamp to stay within range
    CombParam &p0 = op.params[0], &p1 = op.params[1];
    float r0 = inv0 ? 1.0f - *p0.r : *p0.r, g0 = inv0 ? 1.0f - *p0.g : *p0.g, b0 = inv0 ? 1.0f - *p0.b : *p0.b;
    float r1 = inv1 ? 1.0f - *p1.r : *p1.r, g1 = inv1 ? 1.0f - *p1.g : *p1.g, b1 = inv1 ? 1.0f - *p1.b : *p1.b;
    op.out->r = op.out->g = op.out->b = std::min(1.0f, std::max(0.0f, 4.0f * ((r0 - 0.5f)
        * (r1 - 0.5f) + (g0 - 0.5f) * (g1 - 0.5f) + (b0 - 0.5f) * (b1 - 0.5f))));
}

template <bool inv0, bool inv1, bool inv2> void GpuRenderSoft::combRgbMuladd(CombOpcode &op) {
    // Perform an RGB combiner multiply-add operation, and clamp to stay within range
    CombParam &p0 = op.params[0], &p1 = op.params[1], &p2 = op.params[2];
    float r0 = inv0 ? 1.0f - *p0.r : *p0.r, g0 = inv0 ? 1.0f - *p0.g : *p0.g, b0 = inv0 ? 1.0f - *p0.b : *p0.b;
    float r1 = inv1 ? 1.0f - *p1.r : *p1.r, g1 = inv1 ? 1.0f - *p1.g : *p1.g, b1 = inv1 ? 1.0f - *p1.b : *p1.b;
    float r2 = inv2 ? 1.0f - *p2.r : *p2.r, g2 = inv2 ? 1.0f - *p2.g : *p2.g, b2 = inv2 ? 1.0f - *p2.b : *p2.b;
    op.out->r = std::min(1.0f, std::max(0.0f, (r0 * r1) + r2));
    op.out->g = std::min(1.0f, std::max(0.0f, (g0 * g1) + g2));
    op.out->b = std::min(1.0f, std::max(0.0f, (b0 * b1) + b2));
}

template <bool inv0, bool inv1, bool inv2> void GpuRenderSoft::combRgbAddmul(CombOpcode &op) {
    // Perform an RGB combiner add-multiply operation, and clamp to stay within range
    CombParam &p0 = op.params[0], &p1 = op.params[1], &p2 = op.params[2];
    float r0 = inv0 ? 1.0f - *p0.r : *p0.r, g0 = inv0 ? 1.0f - *p0.g : *p0.g, b0 = inv0 ? 1.0f - *p0.b : *p0.b;
    float r1 = inv1 ? 1.0f - *p1.r : *p1.r, g1 = inv1 ? 1.0f - *p1.g : *p1.g, b1 = inv1 ? 1.0f - *p1.b : *p1.b;
    float r2 = inv2 ? 1.0f - *p2.r : *p2.r, g2 = inv2 ? 1.0f - *p2.g : *p2.g, b2 = inv2 ? 1.0f - *p2.b : *p2.b;
    op.out->r = std::min(1.0f, std::max(0.0f, (r0 + r1) * r2));
    op.out->g = std::min(1.0f, std::max(0.0f, (g0 + g1) * g2));
    op.out->b = std::min(1.0f, std::max(0.0f, (b0 + b1) * b2));
}

void GpuRenderSoft::combRgbUnk(CombOpcode &op) {
    // Stub invalid RGB combiner operations
    op.out->r = 1.0f;
    op.out->g = 1.0f;
    op.out->b = 1.0f;
}

template <bool inv0> void GpuRenderSoft::combAReplace(CombOpcode &op) {
    // Perform an alpha combiner replace operation, assuming it stays within range
    CombParam &p0 = op.params[0];
    op.out->a = inv0 ? 1.0f - *p0.a : *p0.a;
}

template <bool inv0, bool inv1> void GpuRenderSoft::combAMod(CombOpcode &op) {
    // Perform an alpha combiner modulate operation, assuming it stays within range
    CombParam &p0 = op.params[0], &p1 = op.params[1];
    float a0 = inv0 ? 1.0f - *p0.a : *p0.a;
    float a1 = inv1 ? 1.0f - *p1.a : *p1.a;
    op.out->a = a0 * a1;
}

template <bool inv0, bool inv1> void GpuRenderSoft::combAAdd(CombOpcode &op) {
    // Perform an alpha combiner add operation, and clamp to stay within range
    CombParam &p0 = op.params[0], &p1 = op.params[1];
    float a0 = inv0 ? 1.0f - *p0.a : *p0.a;
    float a1 = inv1 ? 1.0f - *p1.a : *p1.a;
    op.out->a = std::min(1.0f, std::max(0.0f, a0 + a1));
}

template <bool inv0, bool inv1> void GpuRenderSoft::combAAdds(CombOpcode &op) {
    // Perform an alpha combiner signed add operation, and clamp to stay within range
    CombParam &p0 = op.params[0], &p1 = op.params[1];
    float a0 = inv0 ? 1.0f - *p0.a : *p0.a;
    float a1 = inv1 ? 1.0f - *p1.a : *p1.a;
    op.out->a = std::min(1.0f, std::max(0.0f, a0 + a1 - 0.5f));
}

template <bool inv0, bool inv1, bool inv2> void GpuRenderSoft::combAInterp(CombOpcode &op) {
    // Perform an alpha combiner interpolate operation, assuming it stays within range
    CombParam &p0 = op.params[0], &p1 = op.params[1], &p2 = op.params[2];
    float a0 = inv0 ? 1.0f - *p0.a : *p0.a;
    float a1 = inv1 ? 1.0f - *p1.a : *p1.a;
    float a2 = inv2 ? 1.0f - *p2.a : *p2.a;
    op.out->a = a0 * a2 + a1 * (1.0f - a2);
}

template <bool inv0, bool inv1> void GpuRenderSoft::combASub(CombOpcode &op) {
    // Perform an alpha combiner subtract operation, and clamp to stay within range
    CombParam &p0 = op.params[0], &p1 = op.params[1];
    float a0 = inv0 ? 1.0f - *p0.a : *p0.a;
    float a1 = inv1 ? 1.0f - *p1.a : *p1.a;
    op.out->a = std::min(1.0f, std::max(0.0f, a0 - a1));
}

template <bool inv0, bool inv1> void GpuRenderSoft::combADot3(CombOpcode &op) {
    // Perform an alpha combiner dot-3 operation, and clamp to stay within range
    CombParam &p0 = op.params[0], &p1 = op.params[1];
    float r0 = inv0 ? 1.0f - *p0.r : *p0.r, g0 = inv0 ? 1.0f - *p0.g : *p0.g, b0 = inv0 ? 1.0f - *p0.b : *p0.b;
    float r1 = inv1 ? 1.0f - *p1.r : *p1.r, g1 = inv1 ? 1.0f - *p1.g : *p1.g, b1 = inv1 ? 1.0f - *p1.b : *p1.b;
    op.out->a = std::min(1.0f, std::max(0.0f, 4.0f * ((r0 - 0.5f) *
        (r1 - 0.5f) + (g0 - 0.5f) * (g1 - 0.5f) + (b0 - 0.5f) * (b1 - 0.5f))));
}

template <bool inv0, bool inv1, bool inv2> void GpuRenderSoft::combAMuladd(CombOpcode &op) {
    // Perform an alpha combiner multiply-add operation, and clamp to stay within range
    CombParam &p0 = op.params[0], &p1 = op.params[1], &p2 = op.params[2];
    float a0 = inv0 ? 1.0f - *p0.a : *p0.a;
    float a1 = inv1 ? 1.0f - *p1.a : *p1.a;
    float a2 = inv2 ? 1.0f - *p2.a : *p2.a;
    op.out->a = std::min(1.0f, std::max(0.0f, (a0 * a1) + a2));
}

template <bool inv0, bool inv1, bool inv2> void GpuRenderSoft::combAAddmul(CombOpcode &op) {
    // Perform an alpha combiner add-multiply operation, and clamp to stay within range
    CombParam &p0 = op.params[0], &p1 = op.params[1], &p2 = op.params[2];
    float a0 = inv0 ? 1.0f - *p0.a : *p0.a;
    float a1 = inv1 ? 1.0f - *p1.a : *p1.a;
    float a2 = inv2 ? 1.0f - *p2.a : *p2.a;
    op.out->a = std::min(1.0f, std::max(0.0f, (a0 + a1) * a2));
}

void GpuRenderSoft::combAUnk(CombOpcode &op) {
    // Stub invalid alpha combiner operations
    op.out->a = 1.0f;
}

void GpuRenderSoft::drawPixel(SoftVertex &p) {
    // Check bounds and convert coordinates to an 8x8 tile offset
    int x = int(p.x) - viewX;
    int y = (flipY ? (bufHeight - int(p.y) - 1) : int(p.y)) - viewY;
    if (x < 0 || x >= bufWidth || y < 0 || y >= bufHeight) return;
    uint32_t val, ofs = (((y >> 3) * (bufWidth >> 3) + (x >> 3)) << 6);
    ofs |= ((y << 3) & 0x20) | ((y << 2) & 0x8) | ((y << 1) & 0x2);
    ofs |= ((x << 2) & 0x10) | ((x << 1) & 0x4) | (x & 0x1);

    // Perform stencil testing on the pixel if enabled
    uint8_t stencil = 0;
    if (stencilEnable) {
        // Read and mask the buffer and reference values
        if (depbufFmt == DEP_24S8)
            stencil = core.memory.read<uint8_t>(ARM11, depbufAddr + ofs * 4 + 3) & stencilMasks[0];
        uint8_t ref = (stencilValue & stencilMasks[1]);

        // Compare the incoming stencil value with the reference
        bool pass;
        switch (stencilFunc) {
            case TEST_NV: pass = false; break;
            case TEST_AL: pass = true; break;
            case TEST_EQ: pass = (stencil == ref); break;
            case TEST_NE: pass = (stencil != ref); break;
            case TEST_LT: pass = (stencil < ref); break;
            case TEST_LE: pass = (stencil <= ref); break;
            case TEST_GT: pass = (stencil > ref); break;
            case TEST_GE: pass = (stencil >= ref); break;
        }

        // If failed, perform the fail operation on the buffer and don't draw
        if (!pass) {
            if (depbufFmt == DEP_24S8)
                core.memory.write<uint8_t>(ARM11, depbufAddr + ofs * 4 + 3, stencilOp(stencil, stencilFail));
            return;
        }
    }

    // Read the current depth and scale the incoming value based on buffer format
    uint32_t depth = 0;
    switch (depbufFmt) {
    case DEP_16:
        depth = core.memory.read<uint16_t>(ARM11, depbufAddr + ofs * 2);
        val = std::max<int>(0, p.z * -0xFFFF);
        break;
    case DEP_24:
        depth = core.memory.read<uint32_t>(ARM11, depbufAddr + ofs * 3) & 0xFFFFFF;
        val = std::max<int>(0, p.z * -0xFFFFFF);
        break;
    case DEP_24S8:
        depth = core.memory.read<uint32_t>(ARM11, depbufAddr + ofs * 4) & 0xFFFFFF;
        val = std::max<int>(0, p.z * -0xFFFFFF);
        break;
    }

    // Compare the incoming depth value with the current one
    bool pass;
    switch (depthFunc) {
        case TEST_NV: pass = false; break;
        case TEST_AL: pass = true; break;
        case TEST_EQ: pass = (val == depth); break;
        case TEST_NE: pass = (val != depth); break;
        case TEST_LT: pass = (val < depth); break;
        case TEST_LE: pass = (val <= depth); break;
        case TEST_GT: pass = (val > depth); break;
        case TEST_GE: pass = (val >= depth); break;
    }

    // Perform the stencil depth pass/fail operation if enabled, and don't draw if failed
    if (!pass) {
        if (stencilEnable && depbufFmt == DEP_24S8)
            core.memory.write<uint8_t>(ARM11, depbufAddr + ofs * 4 + 3, stencilOp(stencil, stenDepFail));
        return;
    }
    else if (stencilEnable && depbufFmt == DEP_24S8) {
        core.memory.write<uint8_t>(ARM11, depbufAddr + ofs * 4 + 3, stencilOp(stencil, stenDepPass));
    }

    // Get source color values from the texture combiner
    updateCombine(p);
    SoftColor s0 = prevBuffer[combEnd], d0;

    // Compare the source alpha value with the provided one
    switch (alphaFunc) {
        case TEST_NV: return;
        case TEST_AL: break;
        case TEST_EQ: if (s0.a == alphaValue) break; return;
        case TEST_NE: if (s0.a != alphaValue) break; return;
        case TEST_LT: if (s0.a < alphaValue) break; return;
        case TEST_LE: if (s0.a <= alphaValue) break; return;
        case TEST_GT: if (s0.a > alphaValue) break; return;
        case TEST_GE: if (s0.a >= alphaValue) break; return;
    }

    // Store the incoming depth value based on buffer format if enabled
    if (depbufMask & BIT(1)) {
        switch (depbufFmt) {
        case DEP_16:
            core.memory.write<uint16_t>(ARM11, depbufAddr + ofs * 2, val);
            break;
        case DEP_24:
            val |= core.memory.read<uint8_t>(ARM11, depbufAddr + ofs * 3 + 3) << 24;
            core.memory.write<uint32_t>(ARM11, depbufAddr + ofs * 3, val);
            break;
        case DEP_24S8:
            val |= core.memory.read<uint8_t>(ARM11, depbufAddr + ofs * 4 + 3) << 24;
            core.memory.write<uint32_t>(ARM11, depbufAddr + ofs * 4, val);
            break;
        }
    }

    // Read color values to blend with based on buffer format
    switch (colbufFmt) {
    case COL_RGBA8:
        val = core.memory.read<uint32_t>(ARM11, colbufAddr + ofs * 4);
        d0.r = float((val >> 24) & 0xFF) / 0xFF;
        d0.g = float((val >> 16) & 0xFF) / 0xFF;
        d0.b = float((val >> 8) & 0xFF) / 0xFF;
        d0.a = float((val >> 0) & 0xFF) / 0xFF;
        break;
    case COL_RGB8:
        d0.r = float(core.memory.read<uint8_t>(ARM11, colbufAddr + ofs * 3 + 2)) / 0xFF;
        d0.g = float(core.memory.read<uint8_t>(ARM11, colbufAddr + ofs * 3 + 1)) / 0xFF;
        d0.b = float(core.memory.read<uint8_t>(ARM11, colbufAddr + ofs * 3 + 0)) / 0xFF;
        d0.a = 1.0f;
        break;
    case COL_RGB565:
        val = core.memory.read<uint16_t>(ARM11, colbufAddr + ofs * 2);
        d0.r = float((val >> 11) & 0x1F) / 0x1F;
        d0.g = float((val >> 5) & 0x3F) / 0x3F;
        d0.b = float((val >> 0) & 0x1F) / 0x1F;
        d0.a = 1.0f;
        break;
    case COL_RGB5A1:
        val = core.memory.read<uint16_t>(ARM11, colbufAddr + ofs * 2);
        d0.r = float((val >> 11) & 0x1F) / 0x1F;
        d0.g = float((val >> 6) & 0x1F) / 0x1F;
        d0.b = float((val >> 1) & 0x1F) / 0x1F;
        d0.a = (val & BIT(0)) ? 1.0f : 0.0f;
        break;
    case COL_RGBA4:
        val = core.memory.read<uint16_t>(ARM11, colbufAddr + ofs * 2);
        d0.r = float((val >> 12) & 0xF) / 0xF;
        d0.g = float((val >> 8) & 0xF) / 0xF;
        d0.b = float((val >> 4) & 0xF) / 0xF;
        d0.a = float((val >> 0) & 0xF) / 0xF;
        break;
    case COL_UNK:
        return;
    }

    // Multiply source RGB values with the selected operand
    SoftColor s1 = s0;
    switch (blendOpers[0]) {
        case BLND_ZERO: s1.r = s1.g = s1.b = 0.0f; break;
        case BLND_ONE: break;
        case BLND_SRC: s1.r *= s0.r, s1.g *= s0.g, s1.b *= s0.b; break;
        case BLND_1MSRC: s1.r *= 1.0f - s0.r, s1.g *= 1.0f - s0.g, s1.b *= 1.0f - s0.b; break;
        case BLND_DST: s1.r *= d0.r, s1.g *= d0.g, s1.b *= d0.b; break;
        case BLND_1MDST: s1.r *= 1.0f - d0.r, s1.g *= 1.0f - d0.g, s1.b *= 1.0f - d0.b; break;
        case BLND_SRCA: s1.r *= s0.a, s1.g *= s0.a, s1.b *= s0.a; break;
        case BLND_1MSRCA: s1.r *= 1.0f - s0.a, s1.g *= 1.0f - s0.a, s1.b *= 1.0f - s0.a; break;
        case BLND_DSTA: s1.r *= d0.a, s1.g *= d0.a, s1.b *= d0.a; break;
        case BLND_1MDSTA: s1.r *= 1.0f - d0.a, s1.g *= 1.0f - d0.a, s1.b *= 1.0f - d0.a; break;
        case BLND_CONST: s1.r *= blendColor.r, s1.g *= blendColor.g, s1.b *= blendColor.b; break;
        case BLND_1MCON: s1.r *= 1.0f - blendColor.r, s1.g *= 1.0f - blendColor.g, s1.b *= 1.0f - blendColor.b; break;
        case BLND_CONSTA: s1.r *= blendColor.a, s1.g *= blendColor.a, s1.b *= blendColor.a; break;
        case BLND_1MCONA: s1.r *= 1.0f - blendColor.a, s1.g *= 1.0f - blendColor.a, s1.b *= 1.0f - blendColor.a; break;
        case BLND_ALPHSAT: { float min = std::min(s0.a, 1.0f - d0.a); s1.r *= min, s1.g *= min, s1.b *= min; break; }
    }

    // Multiply source alpha values with the selected operand
    switch (blendOpers[2]) {
        case BLND_ZERO: s1.a = 0.0f; break;
        case BLND_ONE: case BLND_ALPHSAT: break;
        case BLND_SRC: case BLND_SRCA: s1.a *= s0.a; break;
        case BLND_1MSRC: case BLND_1MSRCA: s1.a *= 1.0f - s0.a; break;
        case BLND_DST: case BLND_DSTA: s1.a *= d0.a; break;
        case BLND_1MDST: case BLND_1MDSTA: s1.a *= 1.0f - d0.a; break;
        case BLND_CONST: case BLND_CONSTA: s1.a *= blendColor.a; break;
        case BLND_1MCON: case BLND_1MCONA: s1.a *= 1.0f - blendColor.a; break;
    }

    // Multiply destination RGB values with the selected operand
    SoftColor d1 = d0;
    switch (blendOpers[1]) {
        case BLND_ZERO: d1.r = d1.g = d1.b = 0.0f; break;
        case BLND_ONE: break;
        case BLND_SRC: d1.r *= s0.r, d1.g *= s0.g, d1.b *= s0.b; break;
        case BLND_1MSRC: d1.r *= 1.0f - s0.r, d1.g *= 1.0f - s0.g, d1.b *= 1.0f - s0.b; break;
        case BLND_DST: d1.r *= d0.r, d1.g *= d0.g, d1.b *= d0.b; break;
        case BLND_1MDST: d1.r *= 1.0f - d0.r, d1.g *= 1.0f - d0.g, d1.b *= 1.0f - d0.b; break;
        case BLND_SRCA: d1.r *= s0.a, d1.g *= s0.a, d1.b *= s0.a; break;
        case BLND_1MSRCA: d1.r *= 1.0f - s0.a, d1.g *= 1.0f - s0.a, d1.b *= 1.0f - s0.a; break;
        case BLND_DSTA: d1.r *= d0.a, d1.g *= d0.a, d1.b *= d0.a; break;
        case BLND_1MDSTA: d1.r *= 1.0f - d0.a, d1.g *= 1.0f - d0.a, d1.b *= 1.0f - d0.a; break;
        case BLND_CONST: d1.r *= blendColor.r, d1.g *= blendColor.g, d1.b *= blendColor.b; break;
        case BLND_1MCON: d1.r *= 1.0f - blendColor.r, d1.g *= 1.0f - blendColor.g, d1.b *= 1.0f - blendColor.b; break;
        case BLND_CONSTA: d1.r *= blendColor.a, d1.g *= blendColor.a, d1.b *= blendColor.a; break;
        case BLND_1MCONA: d1.r *= 1.0f - blendColor.a, d1.g *= 1.0f - blendColor.a, d1.b *= 1.0f - blendColor.a; break;
        case BLND_ALPHSAT: { float min = std::min(s0.a, 1.0f - d0.a); d1.r *= min, d1.g *= min, d1.b *= min; break; }
    }

    // Multiply destination alpha values with the selected operand
    switch (blendOpers[3]) {
        case BLND_ZERO: d1.a = 0.0f; break;
        case BLND_ONE: case BLND_ALPHSAT: break;
        case BLND_SRC: case BLND_SRCA: d1.a *= s0.a; break;
        case BLND_1MSRC: case BLND_1MSRCA: d1.a *= 1.0f - s0.a; break;
        case BLND_DST: case BLND_DSTA: d1.a *= d0.a; break;
        case BLND_1MDST: case BLND_1MDSTA: d1.a *= 1.0f - d0.a; break;
        case BLND_CONST: case BLND_CONSTA: d1.a *= blendColor.a; break;
        case BLND_1MCON: case BLND_1MCONA: d1.a *= 1.0f - blendColor.a; break;
    }

    // Blend the source and destination RGB values based on mode
    float r, g, b, a;
    switch (blendModes[0]) {
        default: r = s1.r + d1.r, g = s1.g + d1.g, b = s1.b + d1.b; break;
        case MODE_SUB: r = s1.r - d1.r, g = s1.g - d1.g, b = s1.b - d1.b; break;
        case MODE_RSUB: r = d1.r - s1.r, g = d1.g - s1.g, b = d1.b - s1.b; break;
        case MODE_MIN: r = std::min(s1.r, d1.r), g = std::min(s1.g, d1.g), b = std::min(s1.b, d1.b); break;
        case MODE_MAX: r = std::max(s1.r, d1.r), g = std::max(s1.g, d1.g), b = std::max(s1.b, d1.b); break;
    }

    // Blend the source and destination alpha values based on mode
    switch (blendModes[1]) {
        default: a = s1.a + d1.a; break;
        case MODE_SUB: a = s1.a - d1.a; break;
        case MODE_RSUB: a = d1.a - s1.a; break;
        case MODE_MIN: a = std::min(s1.a, d1.a); break;
        case MODE_MAX: a = std::max(s1.a, d1.a); break;
    }

    // Clamp the final color values
    r = std::min(1.0f, std::max(0.0f, r));
    g = std::min(1.0f, std::max(0.0f, g));
    b = std::min(1.0f, std::max(0.0f, b));
    a = std::min(1.0f, std::max(0.0f, a));

    // Preserve the original value of some channels if any are unmasked
    if (colbufMask != 0xF) {
        if (!colbufMask) return;
        if (~colbufMask & BIT(0)) r = d0.r;
        if (~colbufMask & BIT(1)) g = d0.g;
        if (~colbufMask & BIT(2)) b = d0.b;
        if (~colbufMask & BIT(3)) a = d0.a;
    }

    // Store the final color values based on buffer format
    switch (colbufFmt) {
    case COL_RGBA8:
        val = (int(r * 255) << 24) | (int(g * 255) << 16) | (int(b * 255) << 8) | int(a * 255);
        return core.memory.write<uint32_t>(ARM11, colbufAddr + ofs * 4, val);
    case COL_RGB8:
        core.memory.write<uint8_t>(ARM11, colbufAddr + ofs * 3 + 2, r * 255);
        core.memory.write<uint8_t>(ARM11, colbufAddr + ofs * 3 + 1, g * 255);
        return core.memory.write<uint8_t>(ARM11, colbufAddr + ofs * 3 + 0, b * 255);
    case COL_RGB565:
        val = (int(r * 31) << 11) | (int(g * 63) << 5) | int(b * 31);
        return core.memory.write<uint16_t>(ARM11, colbufAddr + ofs * 2, val);
    case COL_RGB5A1:
        val = (int(r * 31) << 11) | (int(g * 31) << 6) | (int(b * 31) << 1) | (a > 0);
        return core.memory.write<uint16_t>(ARM11, colbufAddr + ofs * 2, val);
    case COL_RGBA4:
        val = (int(r * 15) << 12) | (int(g * 15) << 8) | (int(b * 15) << 4) | int(a * 15);
        return core.memory.write<uint16_t>(ARM11, colbufAddr + ofs * 2, val);
    }
}

void GpuRenderSoft::drawTriangle(SoftVertex &a, SoftVertex &b, SoftVertex &c) {
    // Cull triangles by determining their orientation with a cross product
    float cross = ((b.y - a.y) * (c.x - b.x)) - ((b.x - a.x) * (c.y - b.y));
    if (!std::isfinite(cross) || (cullMode == CULL_FRONT && (cross < 0)) || (cullMode == CULL_BACK && (cross > 0)))
        return;

    // Scale the coordinate steps to screen space
    if (viewStepH <= 0 || viewStepV <= 0) return;
    float ys = viewStepV * viewScaleV;
    float xs = viewStepH * viewScaleH;

    // Sort the vertices by increasing Y-coordinates
    SoftVertex *v[3] = { &a, &b, &c };
    if (v[0]->y > v[1]->y) std::swap(v[0], v[1]);
    if (v[0]->y > v[2]->y) std::swap(v[0], v[2]);
    if (v[1]->y > v[2]->y) std::swap(v[1], v[2]);

    // Check if the texture combiner cache is dirty
    if (combEnd > 5) {
        // Skip over combiners set to simply output the previous color
        combEnd = 5;
        uint8_t &i = combEnd;
        while (i > 0 && combModes[i][0] == MODE_REPLACE && combModes[i][1] == MODE_REPLACE && combSrcs[i][0] ==
            COMB_PREV && combSrcs[i][3] == COMB_PREV && combOpers[i][0] == OPER_SRC && combOpers[i][3] == OPER_SRCA)
            combEnd--;

        // Reset and regenerate the cache
        combCache = {};
        paramMask = combMask = 0;
        cacheCombRgb(combEnd);
        cacheCombA(combEnd);
    }

    // Draw the pixels of a triangle by interpolating between X and Y bounds
    for (float y = roundf(v[0]->y) + ys / 2; y < roundf(v[2]->y); y += ys) {
        int r = (y >= v[1]->y) ? 1 : 0;
        SoftVertex vl = interpolate<true>(*v[0], *v[2], v[0]->y, y, v[2]->y);
        SoftVertex vr = interpolate<true>(*v[r], *v[r + 1], v[r]->y, y, v[r + 1]->y);
        if (vl.x > vr.x) std::swap(vl, vr);
        for (float x = roundf(vl.x) + xs / 2; x < roundf(vr.x); x += xs) {
            SoftVertex vm = interpolate<false>(vl, vr, vl.x, x, vr.x);
            vm.x = x, vm.y = y;
            drawPixel(vm);
        }
    }
}

void GpuRenderSoft::clipTriangle(SoftVertex &a, SoftVertex &b, SoftVertex &c) {
    // Copy the vertices to an initial working buffer
    SoftVertex vert[10], clip[10];
    vert[0] = a, vert[1] = b, vert[2] = c;
    uint8_t size = 3;

    // Clip a triangle on 6 sides using the Sutherland-Hodgman algorithm
    for (int i = 0; i < 6; i++) {
        // Build a list of clipped vertices from the working ones
        uint8_t idx = 0;
        for (int j = 0; j < size; j++) {
            // Get the current and previous working vertices
            SoftVertex &v1 = vert[j];
            SoftVertex &v2 = vert[(j - 1 + size) % size];

            // Get coordinates to check based on the side being clipped against
            float x1, x2;
            switch (i) {
                case 0: x1 = v1.x, x2 = v2.x; break;
                case 1: x1 = -v1.x, x2 = -v2.x; break;
                case 2: x1 = v1.y, x2 = v2.y; break;
                case 3: x1 = -v1.y, x2 = -v2.y; break;
                case 4: x1 = v1.z, x2 = v2.z; break;
                default: x1 = -v1.z, x2 = -v2.z; break;
            }

            // Add vertices to the list, clipping them if out of bounds
            if (x1 >= -v1.w) { // Current in bounds
                if (x2 < -v2.w) // Previous not in bounds
                    clip[idx++] = intersect(v1, v2, x1, x2);
                clip[idx++] = v1;
            }
            else if (x2 >= -v2.w) { // Previous in bounds
                clip[idx++] = intersect(v1, v2, x1, x2);
            }
        }

        // Update the working vertices
        size = idx;
        memcpy(vert, clip, size * sizeof(SoftVertex));
    }

    // Apply perspective division, scale coordinates, and draw clipped triangles in a fan
    if (size < 3) return;
    for (int i = 0; i < size; i++) {
        vert[i].w = 1.0f / vert[i].w;
        vert[i].x = vert[i].x * vert[i].w * viewScaleH + viewScaleH;
        vert[i].y = vert[i].y * vert[i].w * viewScaleV + viewScaleV;
        vert[i].z *= vert[i].w, vert[i].a *= vert[i].w;
        vert[i].r *= vert[i].w, vert[i].g *= vert[i].w, vert[i].b *= vert[i].w;
        vert[i].s0 *= vert[i].w, vert[i].s1 *= vert[i].w, vert[i].s2 *= vert[i].w;
        vert[i].t0 *= vert[i].w, vert[i].t1 *= vert[i].w, vert[i].t2 *= vert[i].w;
        vert[i].qx *= vert[i].w, vert[i].qy *= vert[i].w, vert[i].qz *= vert[i].w, vert[i].qw *= vert[i].w;
        vert[i].vx *= vert[i].w, vert[i].vy *= vert[i].w, vert[i].vz *= vert[i].w;
        if (i >= 2) drawTriangle(vert[0], vert[i - 1], vert[i]);
    }
}

void GpuRenderSoft::submitVertex(SoftVertex &vertex) {
    // Build a triangle based on the current primitive mode
    switch (primMode) {
    case TRIANGLES:
    case GEO_PRIM:
        // Draw separate triangles every 3 vertices
        vertices[vtxCount] = vertex;
        if (++vtxCount < 3) return;
        vtxCount = 0;
        return clipTriangle(vertices[0], vertices[1], vertices[2]);

    case TRI_STRIPS:
        // Draw triangles in strips that reuse the last 2 vertices
        switch (vtxCount++) {
        case 0: case 1:
            vertices[vtxCount - 1] = vertex;
            return;
        case 2: // v0, v1, v2
            vertices[2] = vertex;
            return clipTriangle(vertices[0], vertices[1], vertices[2]);
        case 3: // v2, v1, v3
            vertices[0] = vertex;
            return clipTriangle(vertices[2], vertices[1], vertices[0]);
        case 4: // v2, v3, v4
            vertices[1] = vertex;
            return clipTriangle(vertices[2], vertices[0], vertices[1]);
        case 5: // v4, v3, v5
            vertices[2] = vertex;
            return clipTriangle(vertices[1], vertices[0], vertices[2]);
        case 6: // v4, v5, v6
            vertices[0] = vertex;
            return clipTriangle(vertices[1], vertices[2], vertices[0]);
        default: // v6, v5, v7
            vertices[1] = vertex;
            vtxCount = 2;
            return clipTriangle(vertices[0], vertices[2], vertices[1]);
        }

    case TRI_FANS:
        // Draw triangles in a fan that reuses the first vertex
        switch (vtxCount++) {
        case 0: case 1:
            vertices[vtxCount - 1] = vertex;
            return;
        case 2: // v0, v1, v2
            vertices[2] = vertex;
            return clipTriangle(vertices[0], vertices[1], vertices[2]);
        default: // v0, v2, v3
            vertices[1] = vertex;
            vtxCount = 2;
            return clipTriangle(vertices[0], vertices[2], vertices[1]);
        }
    }
}

void GpuRenderSoft::setPrimMode(PrimMode mode) {
    // Change primitive mode and reset the vertex count
    primMode = mode;
    vtxCount = 0;
}

void GpuRenderSoft::setTexAddr(int i, uint32_t address) {
    // Set one of the texture addresses and invalidate its cache
    texAddrs[i] = address;
    invalidateTexels(i);
}

void GpuRenderSoft::setTexDims(int i, uint16_t width, uint16_t height) {
    // Set one of the texture unit widths/heights and invalidate its cache
    texWidths[i] = width;
    texHeights[i] = height;
    invalidateTexels(i);
}

void GpuRenderSoft::setTexBorder(int i, float *color) {
    // Set one of the texture unit border colors
    texBorders[i].r = color[0];
    texBorders[i].g = color[1];
    texBorders[i].b = color[2];
    texBorders[i].a = color[3];
}

void GpuRenderSoft::setTexFmt(int i, TexFmt format) {
    // Set one of the texture formats and invalidate its cache
    texFmts[i] = format;
    invalidateTexels(i);
}

void GpuRenderSoft::setTexWrap(int i, TexWrap wrapS, TexWrap wrapT) {
    // Set one of the texture S/T wrap types
    texWrapS[i] = wrapS;
    texWrapT[i] = wrapT;
}

void GpuRenderSoft::setTexFilter(int i, bool magFilter, bool minFilter) {
    // Set one of the texture magnification filter types
    // TODO: implement LOD and use minification types too
    texFilters[i] = magFilter;
}

void GpuRenderSoft::setCombSrcs(int i, CombSrc *srcs) {
    // Set a group of texture combiner sources and invalidate the cache
    memcpy(combSrcs[i], srcs, sizeof(combSrcs[i]));
    combEnd = -1;
}

void GpuRenderSoft::setCombOpers(int i, CombOper *opers) {
    // Set a group of texture combiner operands and invalidate the cache
    memcpy(combOpers[i], opers, sizeof(combOpers[i]));
    combEnd = -1;
}

void GpuRenderSoft::setCombModes(int i, CalcMode *modes) {
    // Set a group of texture combiner modes and invalidate the cache
    memcpy(combModes[i], modes, sizeof(combModes[i]));
    combEnd = -1;
}

void GpuRenderSoft::setCombColor(int i, float *color) {
    // Set one of the texture combiner constant colors
    combColors[i].r = color[0];
    combColors[i].g = color[1];
    combColors[i].b = color[2];
    combColors[i].a = color[3];
}

void GpuRenderSoft::setCombBufColor(float *color) {
    // Set the texture combiner initial buffer color
    combBufColor.r = color[0];
    combBufColor.g = color[1];
    combBufColor.b = color[2];
    combBufColor.a = color[3];
}

void GpuRenderSoft::setCombBufMask(uint8_t mask) {
    // Set a texture combiner buffer mask and invalidate the cache
    combBufMask = mask;
    combEnd = -1;
}

void GpuRenderSoft::setBlendOpers(BlendOper *opers) {
    // Set all the blender operands
    memcpy(blendOpers, opers, sizeof(blendOpers));
}

void GpuRenderSoft::setBlendModes(CalcMode *modes) {
    // Set all the blender modes
    memcpy(blendModes, modes, sizeof(blendModes));
}

void GpuRenderSoft::setBlendColor(float *color) {
    // Set the blender constant color
    blendColor.r = color[0];
    blendColor.g = color[1];
    blendColor.b = color[2];
    blendColor.a = color[3];
}

void GpuRenderSoft::setAlphaTest(TestFunc func, float value) {
    // Set the alpha test function and value
    alphaFunc = func;
    alphaValue = value;
}

void GpuRenderSoft::setStencilTest(TestFunc func, bool enable) {
    // Set the stencil test function and toggle
    stencilFunc = func;
    stencilEnable = enable;
}

void GpuRenderSoft::setStencilOps(StenOper fail, StenOper depFail, StenOper depPass) {
    // Set the stencil test result operations
    stencilFail = fail;
    stenDepFail = depFail;
    stenDepPass = depPass;
}

void GpuRenderSoft::setStencilMasks(uint8_t bufMask, uint8_t refMask) {
    // Set the stencil buffer and reference value masks
    stencilMasks[0] = bufMask;
    stencilMasks[1] = refMask;
}

void GpuRenderSoft::setLightSpec0(int i, float r, float g, float b) {
    // Set a light source's first specular color
    lights[i].specular0[0] = r;
    lights[i].specular0[1] = g;
    lights[i].specular0[2] = b;
}

void GpuRenderSoft::setLightSpec1(int i, float r, float g, float b) {
    // Set a light source's second specular color
    lights[i].specular1[0] = r;
    lights[i].specular1[1] = g;
    lights[i].specular1[2] = b;
}

void GpuRenderSoft::setLightDiff(int i, float r, float g, float b) {
    // Set a light source's diffuse color
    lights[i].diffuse[0] = r;
    lights[i].diffuse[1] = g;
    lights[i].diffuse[2] = b;
}

void GpuRenderSoft::setLightAmb(int i, float r, float g, float b) {
    // Set a light source's ambient color
    lights[i].ambient[0] = r;
    lights[i].ambient[1] = g;
    lights[i].ambient[2] = b;
}

void GpuRenderSoft::setLightVector(int i, float x, float y, float z) {
    // Set a light source's position/direction vector
    lights[i].x = x;
    lights[i].y = y;
    lights[i].z = z;
}

void GpuRenderSoft::setLightSpot(int i, float x, float y, float z) {
    // Set a light source's spotlight vector
    lights[i].px = x;
    lights[i].py = y;
    lights[i].pz = z;
}

void GpuRenderSoft::setLightAtten(int i, float bias, float scale) {
    // Set a light source's attenuation bias and scale
    lights[i].atnBias = bias;
    lights[i].atnScale = scale;
}

void GpuRenderSoft::setLightConfig(int i, bool direction, bool twoSided) {
    // Set a light source's type and side configuration
    lights[i].direction = direction;
    lights[i].twoSided = twoSided;
}

void GpuRenderSoft::setLightBaseAmb(float r, float g, float b) {
    // Set the scene's base ambient color
    baseAmbient[0] = r;
    baseAmbient[1] = g;
    baseAmbient[2] = b;
}

void GpuRenderSoft::setLightLutVal(LutId id, int i, float entry, float diff) {
    // Get a LUT pointer based on its ID
    float (*lut)[2];
    switch (id) {
        case LUT_D0: lut = lutD0; break;
        case LUT_D1: lut = lutD1; break;
        case LUT_FR: lut = lutFr; break;
        case LUT_RB: lut = lutRb; break;
        case LUT_RG: lut = lutRg; break;
        case LUT_RR: lut = lutRr; break;
        case LUT_SP0: lut = lutSp[0]; break;
        case LUT_SP1: lut = lutSp[1]; break;
        case LUT_SP2: lut = lutSp[2]; break;
        case LUT_SP3: lut = lutSp[3]; break;
        case LUT_SP4: lut = lutSp[4]; break;
        case LUT_SP5: lut = lutSp[5]; break;
        case LUT_SP6: lut = lutSp[6]; break;
        case LUT_SP7: lut = lutSp[7]; break;
        case LUT_DA0: lut = lutDa[0]; break;
        case LUT_DA1: lut = lutDa[1]; break;
        case LUT_DA2: lut = lutDa[2]; break;
        case LUT_DA3: lut = lutDa[3]; break;
        case LUT_DA4: lut = lutDa[4]; break;
        case LUT_DA5: lut = lutDa[5]; break;
        case LUT_DA6: lut = lutDa[6]; break;
        case LUT_DA7: lut = lutDa[7]; break;
        default: return;
    }

    // Set a LUT entry's value and difference
    lut[i][0] = entry;
    lut[i][1] = diff;
}

void GpuRenderSoft::setLightMap(int8_t *map) {
    // Update the ordered map of enabled lights
    for (int i = 0; i < 9; i++) {
        if (map[i] < 0) { // End
            lightMap[i] = nullptr;
            return;
        }
        lightMap[i] = &lights[map[i]];
    }
}

void GpuRenderSoft::setLightLutAbs(bool *flags) {
    // Update the light LUT absolute flags
    memcpy(lutAbsFlags, flags, sizeof(lutAbsFlags));
}

void GpuRenderSoft::setLightLutInps(LutInput *inputs) {
    // Update the light LUT input selections
    memcpy(lutInputs, inputs, sizeof(lutInputs));
}

void GpuRenderSoft::setLightLutScls(float *scales) {
    // Update the light LUT output scales
    memcpy(lutScales, scales, sizeof(lutScales));
}

void GpuRenderSoft::setBufferDims(uint16_t width, uint16_t height, bool flip) {
    // Set the render buffer width, height, and Y-flip
    bufWidth = width;
    bufHeight = height;
    flipY = flip;
}
