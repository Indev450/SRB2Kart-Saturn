// SONIC ROBO BLAST 2
//-----------------------------------------------------------------------------
// Copyright (C) 2021 by Sonic Team Junior.
//
// This program is free software distributed under the
// terms of the GNU General Public License, version 2.
// See the 'LICENSE' file for more details.
//-----------------------------------------------------------------------------
/// \file hw_shaders.h
/// \brief Handles the shaders used by the game.

#ifndef _HW_SHADERS_H_
#define _HW_SHADERS_H_

#include "../doomtype.h"

// ================
//  Vertex shaders
// ================

//
// Generic vertex shader
//

#define GLSL_DEFAULT_VERTEX_SHADER \
	"void main()\n" \
	"{\n" \
		"gl_Position = gl_ProjectionMatrix * gl_ModelViewMatrix * gl_Vertex;\n" \
		"gl_FrontColor = gl_Color;\n" \
		"gl_TexCoord[0].xy = gl_MultiTexCoord0.xy;\n" \
		"gl_ClipVertex = gl_ModelViewMatrix * gl_Vertex;\n" \
	"}\0"

// reinterpretation of sprite lighting for models
// it's a combination of how it works for normal sprites & papersprites
#define GLSL_MODEL_LIGHTING_VERTEX_SHADER \
	"uniform float lighting;\n" \
	"uniform vec3 light_dir;\n" \
	"uniform float light_contrast;\n" \
	"uniform float light_backlight;\n" \
	"void main()\n" \
	"{\n" \
		"gl_Position = gl_ProjectionMatrix * gl_ModelViewMatrix * gl_Vertex;\n" \
		"float light = lighting;\n" \
		"if (length(light_dir) > 0.000001) {\n" \
			"mat4 m4 = gl_ProjectionMatrix * gl_ModelViewMatrix;\n" \
			"mat3 m3 = mat3( m4[0].xyz, m4[1].xyz, m4[2].xyz );\n" \
			"float extralight = -dot(normalize(gl_Normal * m3), normalize(light_dir));\n" \
			"extralight *= light_contrast - light_backlight;\n" \
			"extralight *= lighting / 255.0;\n" \
			"light += extralight * 2.5;\n" \
		"}\n" \
		"light = clamp(light / 255.0, 0.0, 1.0);\n" \
		"gl_FrontColor = vec4(light, light, light, 1.0);\n" \
		"gl_TexCoord[0].xy = gl_MultiTexCoord0.xy;\n" \
		"gl_ClipVertex = gl_ModelViewMatrix * gl_Vertex;\n" \
	"}\0"

// ==================
//  Fragment shaders
// ==================

//
// Generic fragment shader
//

#define GLSL_DEFAULT_FRAGMENT_SHADER \
	"uniform sampler2D tex;\n" \
	"uniform vec4 poly_color;\n" \
	"void main(void) {\n" \
		"gl_FragColor = texture2D(tex, gl_TexCoord[0].st) * poly_color;\n" \
	"}\0"

//
// Software fragment shader
//

// Include GLSL_FLOOR_FUDGES or GLSL_WALL_FUDGES or define the fudges in shaders that use this macro.

// dither shader based on
// https://github.com/hughsk/glsl-dither/blob/master/8x8.glsl
// https://github.com/libretro/glsl-shaders/blob/master/dithering/shaders/bayer_4x4.glsl
// adapted and messed about to work with srb2 and scale per resolution
#define GLSL_DOOM_COLORMAP_DITHER \
	"float baseValue = max(startmap * STARTMAP_FUDGE - scale * 0.5 * SCALE_FUDGE, cap);\n" \
	"float patscale = min(scr_resolution.x / 1280.0, scr_resolution.y / 720.0);\n" \
	"patscale = max(floor(patscale + 0.5), 1.0);\n" \
	"patscale = 1.0 / patscale;\n" \
	"ivec2 p = ivec2(mod(floor(position * patscale), 4.0));\n" \
	"float depthfactor = clamp((z - 192.0) / (6144.0 - 192.0), 0.0, 1.0);\n" \
	"float bayerMatrix[4*4] = float[4*4](\n" \
		"0.0, 8.0, 2.0, 10.0,\n" \
		"12.0, 4.0, 14.0, 6.0,\n" \
		"3.0, 11.0, 1.0, 9.0,\n" \
		"15.0, 7.0, 13.0, 5.0\n" \
	");\n" \
	"float threshold = 16.0;\n" \
	"#ifdef SRB2_PALETTE_RENDERING\n" \
	"threshold = 11.0;\n" \
	"#endif\n" \
	"threshold = (1.0 - pow(depthfactor, 2.0)) * (bayerMatrix[p.y*4 + p.x] / threshold);\n" \
	"return mix(baseValue + threshold - 0.5 / 16.0, baseValue, depthfactor);\n"

#define GLSL_DOOM_COLORMAP_NODITHER \
	"return max(startmap * STARTMAP_FUDGE - scale * 0.5 * SCALE_FUDGE, cap);\n" \

#define GLSL_DOOM_COLORMAP \
	"uniform vec2 scr_resolution;\n" \
	"float R_DoomColormap(float light, float z, vec2 position)\n" \
	"{\n" \
		"float lightnum = clamp(light / 17.0, 0.0, 15.0);\n" \
		"float lightz = clamp(z / 16.0, 0.0, 127.0);\n" \
		"float startmap = (15.0 - lightnum) * 4.0;\n" \
		"float scale = 160.0 / (lightz + 1.0);\n" \
		"float cap = (155.0 - light) * 0.26;\n" \
		"#ifdef SRB2_LIGHT_DITHER\n" \
		GLSL_DOOM_COLORMAP_DITHER \
		"#else\n" \
		GLSL_DOOM_COLORMAP_NODITHER \
		"#endif\n" \
	"}\n"

// lighting cap adjustment:
// first num (155.0), increase to make it start to go dark sooner
// second num (0.26), increase to make it go dark faster

#define GLSL_DOOM_LIGHT_EQUATION \
	"float R_DoomLightingEquation(float light)\n" \
	"{\n" \
		"float z = gl_FragCoord.z / gl_FragCoord.w;\n" \
		"float colormap = floor(R_DoomColormap(light, z, gl_FragCoord.xy)) + 0.5;\n" \
		"return clamp(colormap, 0.0, 31.0) / 32.0;\n" \
	"}\n"

#define GLSL_SOFTWARE_TINT_EQUATION \
	"if (tint_color.a > 0.0) {\n" \
		"float color_bright = sqrt((base_color.r * base_color.r) + (base_color.g * base_color.g) + (base_color.b * base_color.b));\n" \
		"float strength = sqrt(9.0 * tint_color.a);\n" \
		"final_color.r = clamp((color_bright * (tint_color.r * strength)) + (base_color.r * (1.0 - strength)), 0.0, 1.0);\n" \
		"final_color.g = clamp((color_bright * (tint_color.g * strength)) + (base_color.g * (1.0 - strength)), 0.0, 1.0);\n" \
		"final_color.b = clamp((color_bright * (tint_color.b * strength)) + (base_color.b * (1.0 - strength)), 0.0, 1.0);\n" \
	"}\n"

#define GLSL_SOFTWARE_FADE_EQUATION \
	"float darkness = R_DoomLightingEquation(lighting);\n" \
	"if (fade_start != 0.0 || fade_end != 31.0) {\n" \
		"float fs = fade_start / 31.0;\n" \
		"float fe = fade_end / 31.0;\n" \
		"float fd = fe - fs;\n" \
		"darkness = clamp((darkness - fs) * (1.0 / fd), 0.0, 1.0);\n" \
	"}\n" \
	"final_color = mix(final_color, fade_color, darkness);\n"

#define GLSL_PALETTE_RENDERING \
	"float tex_pal_idx = texture3D(palette_lookup_tex, vec3((texel * 63.0 + 0.5) / 64.0))[0] * 255.0;\n" \
	"float z = gl_FragCoord.z / gl_FragCoord.w;\n" \
	"float light_y = clamp(floor(R_DoomColormap(lighting, z, gl_FragCoord.xy)), 0.0, 31.0);\n" \
	"vec2 lighttable_coord = vec2((tex_pal_idx + 0.5) / 256.0, (light_y + 0.5) / 32.0);\n" \
	"vec4 final_color = texture2D(lighttable_tex, lighttable_coord);\n" \
	"final_color.a = texel.a * poly_color.a;\n" \
	"gl_FragColor = final_color;\n" \

#define GLSL_SOFTWARE_FRAGMENT_SHADER \
	"#ifdef SRB2_PALETTE_RENDERING\n" \
	"uniform sampler2D tex;\n" \
	"uniform sampler3D palette_lookup_tex;\n" \
	"uniform sampler2D lighttable_tex;\n" \
	"uniform vec4 poly_color;\n" \
	"uniform float lighting;\n" \
	GLSL_DOOM_COLORMAP \
	"void main(void) {\n" \
		"vec4 texel = texture2D(tex, gl_TexCoord[0].st);\n" \
		GLSL_PALETTE_RENDERING \
	"}\n" \
	"#else\n" \
	"uniform sampler2D tex;\n" \
	"uniform vec4 poly_color;\n" \
	"uniform vec4 tint_color;\n" \
	"uniform vec4 fade_color;\n" \
	"uniform float lighting;\n" \
	"uniform float fade_start;\n" \
	"uniform float fade_end;\n" \
	GLSL_DOOM_COLORMAP \
	GLSL_DOOM_LIGHT_EQUATION \
	"void main(void) {\n" \
		"vec4 texel = texture2D(tex, gl_TexCoord[0].st);\n" \
		"vec4 base_color = texel * poly_color;\n" \
		"vec4 final_color = base_color;\n" \
		GLSL_SOFTWARE_TINT_EQUATION \
		GLSL_SOFTWARE_FADE_EQUATION \
		"final_color.a = texel.a * poly_color.a;\n" \
		"gl_FragColor = final_color;\n" \
	"}\n" \
	"#endif\0"

// hand tuned adjustments for light level calculation
#define GLSL_FLOOR_FUDGES \
	"#define STARTMAP_FUDGE 1.06\n" \
	"#ifdef SRB2_PALETTE_RENDERING\n" \
		"#define SCALE_FUDGE 1.3\n" \
	"#else\n" \
		"#define SCALE_FUDGE 1.15\n" \
	"#endif\n"

#define GLSL_WALL_FUDGES \
	"#define STARTMAP_FUDGE 1.05\n" \
	"#define SCALE_FUDGE 2.2\n"

#define GLSL_FLOOR_FRAGMENT_SHADER \
	"#version 120\n" \
	GLSL_FLOOR_FUDGES \
	GLSL_SOFTWARE_FRAGMENT_SHADER

// this is very backwards
// but we wanna have the game look like vanilla does
// oh well
#define GLSL_WALL_FRAGMENT_SHADER \
	"#version 120\n" \
	"#ifdef SRB2_PALETTE_RENDERING\n" \
	GLSL_WALL_FUDGES \
	"#else\n" \
	GLSL_FLOOR_FUDGES \
	"#endif\n" \
	GLSL_SOFTWARE_FRAGMENT_SHADER

//
// Water surface shader
//
// Mostly guesstimated, rather than the rest being built off Software science.
// Still needs to distort things underneath/around the water... // huehueuehuehue
//

// readjusted to match software much more closely

#define GLSL_WATER_CONST \
	"const float freq = 0.07;\n" \
	"const float amp = 0.07;\n" \
	"const float amp_t = 0.025;\n" \
	"const float speed = 4.0;\n" \
	"const float pi = 3.14159;\n" \
	"const float falltresh = 0.007;\n" \

#define GLSL_WATER_TEXEL \
	"float water_z = (gl_FragCoord.z / gl_FragCoord.w) / 2.0;\n" \
	"float a = -pi * (water_z * freq) + (leveltime * speed);\n" \
	"float falloff = 1.0 / (1.0 + water_z * falltresh);\n" \
	"float distort = sin(a) * amp * falloff;\n" \
	"vec4 texel = texture2D(tex, vec2(gl_TexCoord[0].s - distort, gl_TexCoord[0].t));\n" \

#define GLSL_WATER_FRAGMENT_SHADER \
	"#version 120\n" \
	GLSL_FLOOR_FUDGES \
	GLSL_WATER_CONST \
	"#ifdef SRB2_PALETTE_RENDERING\n" \
	"uniform sampler2D tex;\n" \
	"uniform sampler3D palette_lookup_tex;\n" \
	"uniform sampler2D lighttable_tex;\n" \
	"uniform vec4 poly_color;\n" \
	"uniform float lighting;\n" \
	"uniform float leveltime;\n" \
	GLSL_DOOM_COLORMAP \
	"void main(void) {\n" \
		GLSL_WATER_TEXEL \
		GLSL_PALETTE_RENDERING \
	"}\n" \
	"#else\n" \
	"uniform sampler2D tex;\n" \
	"uniform vec4 poly_color;\n" \
	"uniform vec4 tint_color;\n" \
	"uniform vec4 fade_color;\n" \
	"uniform float lighting;\n" \
	"uniform float fade_start;\n" \
	"uniform float fade_end;\n" \
	"uniform float leveltime;\n" \
	GLSL_DOOM_COLORMAP \
	GLSL_DOOM_LIGHT_EQUATION \
	"void main(void) {\n" \
		GLSL_WATER_TEXEL \
		"vec4 base_color = texel * poly_color;\n" \
		"vec4 final_color = base_color;\n" \
		GLSL_SOFTWARE_TINT_EQUATION \
		GLSL_SOFTWARE_FADE_EQUATION \
		"final_color.a = texel.a * poly_color.a;\n" \
		"gl_FragColor = final_color;\n" \
	"}\n" \
	"#endif\0"

// water refraction stuff
// this is probably complete shit but i dont care
// got the idea for depth testing from https://lettier.github.io/3d-game-shaders-for-beginners/screen-space-refraction.html
#define GLSL_WATERREFRACT_FRAGMENT_SHADER \
	"#version 120\n" \
	GLSL_WATER_CONST \
	"uniform sampler2D scene_tex;\n" \
	"uniform sampler2D scene_depth_tex;\n" \
	"uniform vec2 scr_resolution;\n" \
	"uniform float leveltime;\n" \
	"void main(void) {\n" \
		"float water_z = (gl_FragCoord.z / gl_FragCoord.w) / 2.0;\n" \
		"float a = -pi * (water_z * freq) + (leveltime * speed);\n" \
		"float falloff = 1.0 / (1.0 + water_z * falltresh);\n" \
		"float distort = sin(a) * amp * falloff;\n" \
		"vec2 uv = (gl_FragCoord.xy / scr_resolution) + vec2(distort, distort * 2.0) * 0.04;\n" \
		"float scenedepth = texture2D(scene_depth_tex, uv).r;\n" \
		"if (scenedepth < gl_FragCoord.z) {\n" \
			"discard;\n" \
		"}\n" \
		"gl_FragColor = texture2D(scene_tex, uv);\n" \
	"}\0"

//
// Fog block shader
//
// Alpha of the planes themselves are still slightly off -- see HWR_FogBlockAlpha
//

// The floor fudges are used, but should the wall fudges be used instead? or something inbetween?
// or separate values for floors and walls? (need to change more than this shader for that)
#define GLSL_FOG_FRAGMENT_SHADER \
	"#version 120\n" \
	GLSL_FLOOR_FUDGES \
	"uniform vec4 tint_color;\n" \
	"uniform vec4 fade_color;\n" \
	"uniform float lighting;\n" \
	"uniform float fade_start;\n" \
	"uniform float fade_end;\n" \
	GLSL_DOOM_COLORMAP \
	GLSL_DOOM_LIGHT_EQUATION \
	"void main(void) {\n" \
		"vec4 base_color = gl_Color;\n" \
		"vec4 final_color = base_color;\n" \
		GLSL_SOFTWARE_TINT_EQUATION \
		GLSL_SOFTWARE_FADE_EQUATION \
		"gl_FragColor = final_color;\n" \
	"}\0"

//
// Sky fragment shader
// Modulates poly_color with gl_Color
//
#define GLSL_SKY_FRAGMENT_SHADER \
	"uniform sampler2D tex;\n" \
	"uniform vec4 poly_color;\n" \
	"void main(void) {\n" \
		"gl_FragColor = texture2D(tex, gl_TexCoord[0].st) * gl_Color * poly_color;\n" \
	"}\0"

//
// Postprocess shaders
//

// Shader for the palette rendering postprocess step
#define GLSL_PALETTE_POSTPROCESS_FRAGMENT_SHADER \
	"uniform sampler2D tex;\n" \
	"uniform sampler3D palette_lookup_tex;\n" \
	"uniform sampler1D palette_tex;\n" \
	"void main(void) {\n" \
		"vec4 texel = texture2D(tex, gl_TexCoord[0].st);\n" \
		"float tex_pal_idx = texture3D(palette_lookup_tex, vec3((texel * 63.0 + 0.5) / 64.0))[0] * 255.0;\n" \
		"float palette_coord = (tex_pal_idx + 0.5) / 256.0;\n" \
		"vec4 final_color = texture1D(palette_tex, palette_coord);\n" \
		"gl_FragColor = final_color;\n" \
	"}\0"

// Applies a palettized colormap fade to tex
#define GLSL_UI_COLORMAP_FADE_FRAGMENT_SHADER \
	"uniform sampler2D tex;\n" \
	"uniform float lighting;\n" \
	"uniform sampler3D palette_lookup_tex;\n" \
	"uniform sampler2D lighttable_tex;\n" \
	"void main(void) {\n" \
		"vec4 texel = texture2D(tex, gl_TexCoord[0].st);\n" \
		"float tex_pal_idx = texture3D(palette_lookup_tex, vec3((texel * 63.0 + 0.5) / 64.0))[0] * 255.0;\n" \
		"vec2 lighttable_coord = vec2((tex_pal_idx + 0.5) / 256.0, (lighting + 0.5) / 32.0);\n" \
		"gl_FragColor = texture2D(lighttable_tex, lighttable_coord);\n" \
	"}\0" \

// pseudo random for glsl
// thanks "stackoverflow.com/a/4275343"
#define GLSL_RANDOM \
	"float Random(float val)\n" \
	"{\n" \
		"return fract(sin((val) * 12.9898 + 78.233) * 43758.5453);\n" \
	"}\n"

// for reference
// sin(leveltime * X + (y) + Y) * Z
// X = Speed, Y = Vertical phase, Z = Amplitude

// this matches software at default res wonderfully
#define GLSL_WATER_POSTPROCESS_FRAGMENT_SHADER \
	"#version 120\n" \
	"uniform sampler2D tex;\n" \
	"uniform vec2 scr_resolution;\n" \
	"uniform vec2 scr_tex_size;\n" \
	"uniform float leveltime;\n" \
	"void main(void) {\n" \
		"vec2 uv = gl_TexCoord[0].st;\n" \
		"vec2 maxuv = scr_resolution / scr_tex_size;\n" \
		"float y = (1.0 - uv.y);\n" \
		"uv.x += sin(leveltime * 3.0 + y * 15.0) * 0.0025;\n" \
		"uv = clamp(uv, vec2(0.0), maxuv - vec2(0.0001));\n" \
		"gl_FragColor = texture2D(tex, uv);\n" \
	"}\0"

#define GLSL_HEAT_POSTPROCESS_FRAGMENT_SHADER \
	"#version 120\n" \
	"uniform sampler2D tex;\n" \
	"uniform vec2 scr_resolution;\n" \
	"uniform vec2 scr_tex_size;\n" \
	"uniform float leveltime;\n" \
	"uniform float heatshift_scale;\n" \
	GLSL_RANDOM \
	"void main(void) {\n" \
		"vec2 uv = gl_TexCoord[0].st;\n" \
		"vec2 maxuv = scr_resolution / scr_tex_size;\n" \
		"float y = (1.0 - uv.y);\n" \
		"#ifdef POSTPROCESS_HEAT_KARTSOFT\n" /*software heatshifter*/ \
			"float ystep = floor(y * (800.0 * heatshift_scale));\n" \
			"float time = floor(leveltime * 35.0);\n" \
			"float heatidx = mod(ystep + time, (800.0 * heatshift_scale));\n" \
			"float rand = Random(heatidx);\n" \
			"if (rand < 0.125) {\n" \
				/* v_video says it shifts 2 pixels to the right, but its more like 4 pixels to the left... */\
				"uv.x += 4.0 * (maxuv.x / (1280.0 * heatshift_scale));\n" \
			"}\n" \
		"#elif defined(POSTPROCESS_HEAT_RR)\n" /*ringracers heat effect*/ \
			"float time = (leveltime * 35.0);\n" \
			"uv.x += max(sin((time / 35.0) * 1.2 - y * 5.0) - 0.995, 0.0);\n" \
			"uv.x -= max(sin(((time + 24.0) / 35.0) * 0.2 - y * 1.5) - 0.990, 0.0);\n" \
		"#else\n" /*kart gl heat effect*/ \
			"uv.x += sin(leveltime * 6.0 + y * 22.5) * 0.00125;\n" \
		"#endif\n" \
		"uv = clamp(uv, vec2(0.0), maxuv - vec2(0.0001));\n" \
		"gl_FragColor = texture2D(tex, uv);\n" \
	"}\0"

// VHS effect as a shader
// basically just what we did before as a shader lul
// the bars are just the RR heat shader repurposed
// thanks "thndl.com/triangle-waves" and "gamedev.stackexchange.com/q/191829"
// for the maths since im super bad at stuff
// 0.159155 = 1/pi*2
#define GLSL_VHS_FRAGMENT_SHADER \
	"#version 120\n" \
	"uniform sampler2D tex;\n" \
	"uniform vec2 scr_resolution;\n" \
	"uniform vec2 scr_tex_size;\n" \
	"uniform float vhs_time;\n" \
	"uniform float vhs_rewind;\n" \
	GLSL_RANDOM \
	"float TrongleWave(float val)\n" \
	"{\n" \
		"return max((1.0 - abs(2.0 * fract((val) * 0.159155) - 1.0)) - 0.87, 0.0);\n" \
	"}\n" \
	"void main(void) {\n" \
		"vec2 uv = gl_TexCoord[0].st;\n" \
		"vec2 maxuv = scr_resolution / scr_tex_size;\n" \
		"float y = (1.0 - uv.y);\n" \
		"float ystep = floor(y * (800.0 / 2.0));\n" \
		"float rand = Random(ystep + vhs_time);\n" \
		"uv.x -= floor(rand * 128.0) / -22000.0;\n" \
		"float updistort = (vhs_rewind > 0.5) ? 0.266667 : 0.16;\n" \
		"float downdistort = updistort / 2.0;\n" \
		"float downspd = (vhs_rewind > 0.5) ? 2.0 : 1.0;\n" \
		"float upspd = (vhs_rewind > 0.5) ? 3.0 : 1.8;\n" \
		"float downbar = TrongleWave(vhs_time * downspd - y * 5.0);\n" \
		"float upbar = TrongleWave((vhs_time * -1.0) * upspd - y * 5.0);\n" \
		"uv.x -= downbar * downdistort;\n" \
		"uv.x += upbar * updistort;\n" \
		"uv.y = clamp(uv.y, 0.0, maxuv.y - 0.0001);\n" \
		"uv.x = mod(uv.x, maxuv.x - 0.0001);\n" \
		"vec4 color = texture2D(tex, uv);\n" \
		"float downcol = step(0.00001, downbar);\n" \
		"float upcol = step(0.00001, upbar);\n" \
		"color.rgb = mix(color.rgb, color.rgb * (210.0 / 255.0), downcol);\n" \
		"color.rgb = mix(color.rgb, color.rgb * (210.0 / 255.0), upcol);\n" \
		"color.a = mix(color.a, color.a * (250.0 / 255.0), downcol);\n" \
		"color.a = mix(color.a, color.a * (250.0 / 255.0), upcol);\n" \
		"gl_FragColor = color;\n" \
	"}\0"

// ================
//  Fallback shaders
// ================

//
// Generic vertex shader
//

#define GLSL_FALLBACK_VERTEX_SHADER \
	"void main()\n" \
	"{\n" \
		"gl_Position = gl_ProjectionMatrix * gl_ModelViewMatrix * gl_Vertex;\n" \
		"gl_FrontColor = gl_Color;\n" \
		"gl_TexCoord[0].xy = gl_MultiTexCoord0.xy;\n" \
		"gl_ClipVertex = gl_ModelViewMatrix * gl_Vertex;\n" \
	"}\0"

//
// Generic fragment shader
//

#define GLSL_FALLBACK_FRAGMENT_SHADER \
	"uniform sampler2D tex;\n" \
	"uniform vec4 poly_color;\n" \
	"void main(void) {\n" \
		"gl_FragColor = texture2D(tex, gl_TexCoord[0].st) * poly_color;\n" \
	"}\0"

#endif


// ================
//  unused shaders
// ================
// mostly for reference

// RRs postprocess shaders for water and heat
#define GLSL_RR_WATER_POSTPROCESS_FRAGMENT_SHADER \
	"uniform sampler2D tex;\n" \
	"uniform vec2 scr_resolution;\n" \
	"uniform vec2 scr_tex_size;\n" \
	"uniform float leveltime;\n" \
	"void main(void) {\n" \
		"vec2 uv = gl_TexCoord[0].st;\n" \
		"vec2 maxuv = scr_resolution / scr_tex_size;\n" \
		"float y = (1.0 - uv.y);\n" \
		"uv.x += sin(leveltime * 2.0 + y * 20.0) * 0.01;\n" \
		"uv = clamp(uv, vec2(0.0), maxuv - vec2(0.0001));\n" \
		"gl_FragColor = texture2D(tex, uv);\n" \
	"}\0"

#define GLSL_RR_HEAT_POSTPROCESS_FRAGMENT_SHADER \
	"uniform sampler2D tex;\n" \
	"uniform vec2 scr_resolution;\n" \
	"uniform vec2 scr_tex_size;\n" \
	"uniform float leveltime;\n" \
	"void main(void) {\n" \
		"vec2 uv = gl_TexCoord[0].st;\n" \
		"vec2 maxuv = scr_resolution / scr_tex_size;\n" \
		"float y = (1.0 - uv.y);\n" \
		"float time = (leveltime * 35.0);\n" \
		"uv.x += max(sin((time / 35.0) * 1.2 - y * 5.0) - 0.995, 0.0);\n" \
		"uv.x -= max(sin(((time + 24.0) / 35.0) * 0.2 - y * 1.5) - 0.990, 0.0);\n" \
		"uv = clamp(uv, vec2(0.0), maxuv - vec2(0.0001));\n" \
		"gl_FragColor = texture2D(tex, uv);\n" \
	"}\0"


// like the fixed function version, this is just the water wave again
// a bit readjusted since the shader wave is more lean
// makes it less nauseating anyways :p
#define GLSL_KARTGL_HEAT_POSTPROCESS_FRAGMENT_SHADER \
	"#version 120\n" \
	"uniform sampler2D tex;\n" \
	"uniform vec2 scr_resolution;\n" \
	"uniform vec2 scr_tex_size;\n" \
	"uniform float leveltime;\n" \
	"void main(void) {\n" \
		"vec2 uv = gl_TexCoord[0].st;\n" \
		"vec2 maxuv = scr_resolution / scr_tex_size;\n" \
		"float y = (1.0 - uv.y);\n" \
		"uv.x += sin(leveltime * 6.0 + y * 22.5) * 0.00125;\n" \
		"uv = clamp(uv, vec2(0.0), maxuv - vec2(0.0001));\n" \
		"gl_FragColor = texture2D(tex, uv);\n" \
	"}\0"

// software renderers heatshifter
// scaled to match default res
#define GLSL_HEATSHIFTER_POSTPROCESS_FRAGMENT_SHADER \
	"#version 120\n" \
	"uniform sampler2D tex;\n" \
	"uniform vec2 scr_resolution;\n" \
	"uniform vec2 scr_tex_size;\n" \
	"uniform float leveltime;\n" \
	GLSL_RANDOM \
	"void main(void) {\n" \
		"vec2 uv = gl_TexCoord[0].st;\n" \
		"vec2 maxuv = scr_resolution / scr_tex_size;\n" \
		"float y = (1.0 - uv.y);\n" \
		"float ystep = floor(y * 800.0);\n" \
		"float time = floor(leveltime * 35.0);\n" \
		"float heatidx = mod(ystep + time, 800.0);\n" \
		"float rand = Random(heatidx);\n" \
		"if (rand < 0.125) {\n" \
			 /* v_video says it shifts 2 pixels to the right, but its more like 4 pixels to the left... */\
			"uv.x += 4.0 * (maxuv.x / 1280.0);\n" \
		"}\n" \
		"uv = clamp(uv, vec2(0.0), maxuv - vec2(0.0001));\n" \
		"gl_FragColor = texture2D(tex, uv);\n" \
	"}\0"
