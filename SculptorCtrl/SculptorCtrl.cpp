#include "SculptorCtrl.h"

#define LLOG(x) // RLOG("SculptorCtrl: " << x)

namespace Upp {

int  SculptorCtrl::depthbits   = 24;
int  SculptorCtrl::stencilbits = 8;
int  SculptorCtrl::msaasamples = 1;
bool SculptorCtrl::doublebuffering = true;
Size SculptorCtrl::currentviewport;

extern void (*restore_gl_viewport__)();

#ifdef PLATFORM_POSIX
int64 GetHeadlessEGLContext();
#endif

SculptorCtrl::SculptorCtrl()
{
	Init();
}

SculptorCtrl::SculptorCtrl(int depthbits, int stencilbits, bool doublebuffer, int samples)
{
	Init();
	SetDepthBits(depthbits);
	SetStencilBits(stencilbits);
	SetDoubleBuffering(doublebuffer);
	SetMSAA(samples);
}

SculptorCtrl::~SculptorCtrl()
{
	if(glpipeline.HasGLResources())
		ExecuteGL([&] { glpipeline.DestroyGL(); });
}

void SculptorCtrl::SetShader(const String& name, const String& vshader, const String& fshader)
{
	SetShader(name, vshader, fshader, glpipeline.IsShaderCacheEnabled());
}

void SculptorCtrl::SetShader(const String& name, const String& vshader, const String& fshader, bool cache)
{
	ClearShaders();
	AddShader(name, vshader, fshader, cache);
}

void SculptorCtrl::AddShader(const String& name, const String& vshader, const String& fshader)
{
	AddShader(name, vshader, fshader, glpipeline.IsShaderCacheEnabled());
}

void SculptorCtrl::AddShader(const String& name, const String& vshader, const String& fshader, bool cache)
{
	auto fn = [&] {
		GLuint newprg = glpipeline.CompileProg(vshader, fshader, cache);
		if(!newprg)
			return;

		int i = GLPipeline::userprograms.Find(name);
		if(i >= 0) {
			GLuint oldprg = GLPipeline::userprograms[i];
			if(oldprg) {
				GLPipeline::InvalidateProgram(oldprg);
				glDeleteProgram(oldprg);
			}
			GLPipeline::userprograms[i] = newprg;
		}
		else
			GLPipeline::userprograms.Add(name, newprg);
	};

	if(GetCurrentGLContext())
		fn();
	else
		ExecuteGL(fn);
}

void SculptorCtrl::RemoveShader(const String& name)
{
	int i = GLPipeline::userprograms.Find(name);
	if(i >= 0) {
		GLuint prg = GLPipeline::userprograms[i];
		if(prg) {
			GLPipeline::InvalidateProgram(prg);
			if(GetCurrentGLContext())
				glDeleteProgram(prg);
			else
				ExecuteGL([=] { glDeleteProgram(prg); });
		}
		GLPipeline::userprograms.Remove(i);
	}
}

void SculptorCtrl::ClearShaders()
{
	if(GLPipeline::userprograms.IsEmpty()) {
		glpipeline.curprogram = 0;
		return;
	}

	for(GLuint prg : GLPipeline::userprograms) {
		if(prg)
			GLPipeline::InvalidateProgram(prg);
	}

	auto fn = [&] {
		for(GLuint prg : GLPipeline::userprograms) {
			if(prg)
				glDeleteProgram(prg);
		}
	};

	if(GetCurrentGLContext())
		fn();
	else
		ExecuteGL(fn);

	GLPipeline::userprograms.Clear();
	glpipeline.curprogram = 0;
}

void SculptorCtrl::SetPostProcess(const String& fsh)
{
	SetPostProcess(fsh, glpipeline.IsShaderCacheEnabled());
}

void SculptorCtrl::SetPostProcess(const String& fsh, bool cache)
{
	ClearPostProcess();
	
	constexpr const char *vsh = R"(
		#version 150 core
		in  vec2 aPos;
		in  vec2 aTex;
		out vec2 vTex;
		void main()
		{
			gl_Position = vec4(aPos, 0.0, 1.0);
			vTex = aTex;
		}
	)";

	auto fn = [&] {
		glpipeline.postprogram = glpipeline.CompileProg(vsh, fsh, cache);
	};

	if(GetCurrentGLContext())
		fn();
	else
		ExecuteGL(fn);
}

void SculptorCtrl::ClearPostProcess()
{
	if(!glpipeline.postprogram)
		return;

	GLuint prg = glpipeline.postprogram;
	glpipeline.postprogram = 0;
	GLPipeline::InvalidateProgram(prg);

	if(GetCurrentGLContext())
		glDeleteProgram(prg);
	else
		ExecuteGL([=] { glDeleteProgram(prg); });
}

void SculptorCtrl::RemoveTexture(int64 id)
{
	int i = GLPipeline::texturecache.Find(id);
	if(i >= 0) {
		GLuint tex = GLPipeline::texturecache[i];
		if(tex) {
			if(GetCurrentGLContext())
				glDeleteTextures(1, &tex);
			else
				ExecuteGL([=] { glDeleteTextures(1, &tex); });
		}
		GLPipeline::texturecache.Remove(i);
	}
}

void SculptorCtrl::ClearTextures()
{
	if(GLPipeline::texturecache.IsEmpty())
		return;

	auto fn = [&] {
		for(GLuint tex : GLPipeline::texturecache) {
			if(tex)
				glDeleteTextures(1, &tex);
		}
	};

	if(GetCurrentGLContext())
		fn();
	else
		ExecuteGL(fn);

	GLPipeline::texturecache.Clear();
}

Size SculptorCtrl::SizeFromDPI(double widthmm, double heightmm, int dpi)
{
	int cx = max(1, fround(widthmm  * dpi / 25.4));
	int cy = max(1, fround(heightmm * dpi / 25.4));
	return Size(cx, cy);
}

void SculptorCtrl::InitPipeline()
{
	if(!initialized) {
		glpipeline.Init();
		initialized = true;
		InitScene();
	}
}

Image SculptorCtrl::RenderToImage(Size sz, bool transparent, int msaa, int supersample)
{
	if(sz.cx <= 0 || sz.cy <= 0)
		return Image();

	int ss = clamp(supersample, 1, 4);
	Size rsz(sz.cx * ss, sz.cy * ss);
	Image out;

	auto fn = [&] {
		MemoryIgnoreLeaksBlock __;

		InitPipeline();

		Size fsz = glpipeline.BeginOffscreen(rsz, msaa);
		if(fsz.cx <= 0 || fsz.cy <= 0)
			return;

		Size pvp = currentviewport;
		currentviewport = fsz;
		SetCurrentViewport();

		GLScene scene(glpipeline);
		Render(scene);
		out = glpipeline.EndOffscreen(transparent);

		currentviewport = pvp;
		if(pvp.cx > 0 && pvp.cy > 0)
			SetCurrentViewport();
	};

	if(GetCurrentGLContext())
		fn();
	else
		ExecuteGL(fn);

	if(!IsNull(out) && out.GetSize() != sz)
		out = Rescale(out, sz);

	return out;
}

Image SculptorCtrl::RenderToPrintImage(double widthmm, double heightmm, int dpi, bool transparent, int msaa, int supersample)
{
	return RenderToImage(SizeFromDPI(widthmm, heightmm, dpi), transparent, msaa, supersample);
}

void SculptorCtrl::DoRender()
{
	MemoryIgnoreLeaksBlock __;

	Size sz = GetSize();
	if(sz.cx <= 0 || sz.cy <= 0)
		return;

	currentviewport = sz;
	SetCurrentViewport();

	InitPipeline();

	glEnable(GL_MULTISAMPLE);
	glpipeline.Begin(sz);
	GLScene scene(glpipeline);
	Render(scene);
	glpipeline.End(sz);
}

void SculptorCtrl::Init()
{
	Transparent();
#ifdef PLATFORM_WIN32
	pane.ctrl = this;
	Add(pane.SizePos());
#endif
	restore_gl_viewport__ = SetCurrentViewport;
	MemoryIgnoreNonMainLeaks();
	MemoryIgnoreNonUppThreadsLeaks();
}

Image SculptorCtrl::MouseEvent(int event, Point p, int zdelta, dword keyflags)
{
	if(mousetarget)
		return mousetarget->MouseEvent(event, p + GetScreenView().TopLeft()
			 - mousetarget->GetScreenView().TopLeft(), zdelta, keyflags);
	return Ctrl::MouseEvent(event, p, zdelta, keyflags);
}

void SculptorCtrl::SetCurrentViewport()
{
	glViewport(0, 0, (GLsizei) currentviewport.cx, (GLsizei) currentviewport.cy);
}

int64 GetCurrentGLContext()
{
#ifdef PLATFORM_WIN32
	return (int64)(intptr_t) wglGetCurrentContext();
#else
	if(GLXContext ctx = glXGetCurrentContext())
		return (int64)(intptr_t) ctx;
	return GetHeadlessEGLContext();
#endif
}

}