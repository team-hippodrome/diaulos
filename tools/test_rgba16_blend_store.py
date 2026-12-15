#!/usr/bin/env python3
"""Check actual Metal store arithmetic against the RDP's integer blender/store."""
from pathlib import Path
import subprocess
import tempfile
import unittest

ROOT = Path(__file__).resolve().parents[1]


class Rgba16BlendStore(unittest.TestCase):
    def test_actual_eligibility_and_device_fallback(self):
        def extract(text, signature):
            start = text.index(signature)
            pos = text.index('{', start) + 1
            depth = 1
            while depth:
                depth += (text[pos] == '{') - (text[pos] == '}')
                pos += 1
            return text[start:pos]
        interpreter = (ROOT / 'libultraship/src/fast/interpreter.cpp').read_text()
        eligible = extract(interpreter, 'static bool Rgba16BlendStoreEligible(')
        metal = (ROOT / 'libultraship/src/fast/backends/gfx_metal.cpp').read_text()
        fallback = extract(metal, '    if (cc_features.opt_rgba16_blend_store &&\n')
        opengl = (ROOT / 'libultraship/src/fast/backends/gfx_opengl.cpp').read_text()
        gl_fallback = extract(opengl, '    if (cc_features.opt_rgba16_blend_store && (!FramebufferFetch()')
        samples = extract(metal, 'static uint32_t ShaderBuildSampleCount(')
        start = interpreter.index('Rgba16BlendStoreEligible(mRdp,')
        end = start + len('Rgba16BlendStoreEligible')
        depth = 0
        while True:
            depth += (interpreter[end] == '(') - (interpreter[end] == ')')
            end += 1
            if depth == 0:
                break
        call = interpreter[start:end]
        eager = next(line.strip() for line in metal.splitlines()
                     if line.strip().startswith('PipelineFor(prg,'))
        self.assertLess(metal.index('msaa_level = ShaderBuildSampleCount(cc_features, msaa_level);'),
                        metal.index('built.msaaLevel = msaa_level;'))
        source = r'''
#include <cassert>
#include <cstdint>
#include <initializer_list>
#include <cstring>
constexpr unsigned G_IM_FMT_RGBA=0, G_IM_SIZ_16b=2, G_MDSFT_CYCLETYPE=20;
constexpr unsigned G_CYC_2CYCLE=1u<<20, FORCE_BL=0x4000;
struct RDP {unsigned color_image_format=0,color_image_size=2,other_mode_h=0x982c0f,other_mode_l=0x0c1841c8;};
''' + eligible + r'''
struct CCFeatures {bool opt_rgba16_blend_store;};
''' + samples + r'''
bool actualCall(RDP* mRdp,unsigned mMsaaLevel) {
 bool mFbActive=false,invisible=false,no_rgba16_store=false;
 struct {bool empty() const{return true;}} mShaderStack;
 struct Api {const char* GetName(){return "Metal";}} api;
 Api* mRapi=&api;
 return ''' + call + r''';
}
unsigned eagerTarget(bool store,unsigned sample,unsigned window) {
 CCFeatures cc_features{store};struct {unsigned msaaLevel;} built{sample};
 struct {unsigned mMsaaLevel;} mFramebuffers[1]={{window}};
 void* prg=nullptr;unsigned selected=0;
 auto PipelineFor=[&](void*,unsigned level){selected=level;};
 ''' + eager + r'''
 return selected;
}
namespace MTL {constexpr int GPUFamilyApple2=2;}
struct Device {bool apple;bool supportsFamily(int) {return apple;}};
bool backend(bool apple,bool alpha,bool srgb,unsigned msaa_level) {
 Device device{apple};Device* mDevice=&device;
 struct {bool opt_rgba16_blend_store=true,opt_alpha;} cc_features{true,alpha};
''' + fallback + r'''
 return cc_features.opt_rgba16_blend_store;
}
bool glBackend(bool fetch,bool alpha,bool mSrgbMode) {
 auto FramebufferFetch = [fetch] {return fetch;};
 struct {bool opt_rgba16_blend_store,opt_alpha;} cc_features{true,alpha};
''' + gl_fallback + r'''
 return cc_features.opt_rgba16_blend_store;
}
int main() {
 RDP r;
 auto allows=[&] {return Rgba16BlendStoreEligible(&r,true,1,false,false,false,"Metal");};
 assert(allows());
 assert(actualCall(&r,1));assert(actualCall(&r,2));assert(actualCall(&r,4));
 assert(!actualCall(&r,8)); // unsupported configuration falls back, even if backend clamps to 4x
 assert(!actualCall(&r,0));assert(!actualCall(&r,3));
 for(unsigned n: {1u,2u,4u,8u}) {
  assert(ShaderBuildSampleCount(CCFeatures{true},n)==1);
  assert(ShaderBuildSampleCount(CCFeatures{false},n)==n);
 }
 assert(eagerTarget(true,1,4)==1);assert(eagerTarget(false,2,4)==4);
 assert(!Rgba16BlendStoreEligible(&r,false,1,false,false,false,"Metal"));
 assert(!Rgba16BlendStoreEligible(&r,true,1,true,false,false,"Metal"));
 assert(!Rgba16BlendStoreEligible(&r,true,1,false,true,false,"Metal"));
 assert(!Rgba16BlendStoreEligible(&r,true,1,false,false,true,"Metal"));
 assert(Rgba16BlendStoreEligible(&r,true,1,false,false,false,"OpenGL"));
 assert(!Rgba16BlendStoreEligible(&r,true,1,false,false,false,"unsupported"));
 for(bool fetch: {false,true}) for(bool alpha: {false,true}) for(bool srgb: {false,true})
  assert(glBackend(fetch,alpha,srgb)==(fetch && alpha && !srgb));
 for(unsigned rgb=0;rgb<4;rgb++)for(unsigned alpha=0;alpha<4;alpha++) {
  r.other_mode_h=(0x982c0f&~0xf0u)|(rgb<<6)|(alpha<<4);
  assert(allows()==(rgb!=2&&alpha!=2));
 }
 r=RDP{};r.color_image_format=4;assert(!allows());
 r=RDP{};r.color_image_size=3;assert(!allows());
 r=RDP{};r.other_mode_h&=~(3u<<20);assert(!allows());
 r=RDP{};r.other_mode_l&=~FORCE_BL;assert(!allows());
 r=RDP{};r.other_mode_l=0xc41041c8;assert(!allows()); // first fog, not identity
 r=RDP{};r.other_mode_l=0x005041c8;assert(!allows()); // two standard blends
 r=RDP{};r.other_mode_l^=1u<<20;assert(!allows());
 assert(backend(true,true,false,1));
 assert(!backend(false,true,false,1));assert(!backend(true,false,false,1));
 assert(!backend(true,true,true,1));assert(backend(true,true,false,2));
 assert(backend(true,true,false,4));
}
'''
        with tempfile.TemporaryDirectory() as tmp:
            cpp = Path(tmp) / 'gate.cpp'
            exe = Path(tmp) / 'gate'
            cpp.write_text(source)
            subprocess.run(['c++', '-std=c++17', str(cpp), '-o', str(exe)],
                           check=True, capture_output=True, text=True)
            subprocess.run([str(exe)], check=True)

    def test_opengl_height_refreshes_each_draw_for_same_shader(self):
        text = (ROOT / 'libultraship/src/fast/backends/gfx_opengl.cpp').read_text()
        start = text.index('void GfxRenderingAPIOGL::SetPerDrawUniforms() {')
        first = text.index('    glUniform1f(mCurrentShaderProgram->noiseScaleLocation,', start)
        last = text.index(';', text.index('    glUniform1f(mCurrentShaderProgram->framebufferHeightLocation,', first)) + 1
        statement = text[first:last]
        self.assertIn('SetPerDrawUniforms();', text[text.index('void GfxRenderingAPIOGL::DrawTriangles('):])
        source = r'''
#include <cassert>
struct Program {int noiseScaleLocation,framebufferHeightLocation;};
struct Frame {unsigned height;};
float uniformHeight,uniformScale;
void glUniform1f(int location,float value) {if(location==5)uniformHeight=value;else{assert(location==4);uniformScale=value;}}
void draw(Program* mCurrentShaderProgram,Frame* mFrameBuffers,unsigned mCurrentFrameBuffer,float mCurrentNoiseScale) {
''' + statement + r'''
}
int main() {
 Program program{4,5};Frame targets[]={{480},{63}};
 draw(&program,targets,0,.5f);assert(uniformHeight==480&&uniformScale==.5f);
 draw(&program,targets,1,1.f);assert(uniformHeight==63&&uniformScale==1.f);
 draw(&program,targets,0,.5f);assert(uniformHeight==480&&uniformScale==.5f);
}
'''
        with tempfile.TemporaryDirectory() as tmp:
            cpp = Path(tmp) / 'gl.cpp'
            exe = Path(tmp) / 'gl'
            cpp.write_text(source)
            result = subprocess.run(['c++', '-std=c++17', str(cpp), '-o', str(exe)],
                                    capture_output=True, text=True)
            self.assertEqual(result.returncode, 0, result.stderr)
            subprocess.run([str(exe)], check=True)

    def test_shader_matches_integer_rdp_for_every_alpha_color_and_dither(self):
        shader = (ROOT / 'libultraship/src/fast/shaders/metal/default.shader.metal').read_text()
        start = shader.index('            float3 memory8 =')
        end = shader.index('            out.color = float4(stored5 / 255.0, 1.0);', start)
        arithmetic = shader[start:end]
        arithmetic = arithmetic.replace('@if(o_rgba16_dither_enabled)', 'if (enabled) {').replace('@end', '}')
        arithmetic = arithmetic.replace('framebuffer_color.xyz', 'destination').replace('texel.xyz', 'sourceColor')
        arithmetic = arithmetic.replace('texel.w', 'alpha').replace('float3', 'float')
        source = r'''
#include <algorithm>
#include <cassert>
#include <cmath>
using std::floor;
float min(float a,float b) {return std::min(a,b);}
float saturate(float v) {return std::clamp(v,0.f,1.f);}
float step(float threshold,float value) {return value>=threshold?1.f:0.f;}
unsigned shader(float sourceColor,float destination,float alpha,float rgba16_dither,bool enabled) {
''' + arithmetic + r'''
 return unsigned(stored5);
}
unsigned store(unsigned c,unsigned d,bool enabled) {
 if (enabled && (c&7)>d) c=std::min(255u,(c&~7u)+8u);
 return c&~7u;
}
int main() {
 for (unsigned a=0;a<256;a++) for(unsigned s=0;s<256;s++)
 for(unsigned m=0;m<256;m+=8) for(unsigned mode=0;mode<9;mode++) {
  bool enabled=mode<8;unsigned d=mode&7;
  unsigned expected=a==255?s:(s*(a>>3)+m*(((~a)&255)>>3)+m)>>5;
  expected=store(expected,d,enabled);
  float q=a==255?1.f:float(a>>3)/32.f;
  unsigned actual=shader(float(s)/255.f,float(m)/255.f,q,float(d),enabled);
  assert(actual==expected);
 }
}
'''
        with tempfile.TemporaryDirectory() as tmp:
            cpp = Path(tmp) / 'check.cpp'
            exe = Path(tmp) / 'check'
            cpp.write_text(source)
            subprocess.run(['c++', '-std=c++17', '-O2', str(cpp), '-o', str(exe)],
                           check=True, capture_output=True, text=True)
            subprocess.run([str(exe)], check=True)


if __name__ == '__main__':
    unittest.main()
