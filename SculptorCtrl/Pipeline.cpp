#include "SculptorCtrl.h"

#define LLOG(x)  // RLOG("GLPipeline: " << x)

namespace Upp {

GLuint GLPipeline::defprogram = 0;
GLuint GLPipeline::postprogram = 0;
GLuint GLPipeline::overlayprog = 0;
GLuint GLPipeline::overlayvbo = 0;
VectorMap<String, GLuint> GLPipeline::userprograms;
VectorMap<int64, GLuint> GLPipeline::texturecache;
VectorMap<GLuint, GLPipeline::ProgUniforms> GLPipeline::progcache;
bool GLPipeline::defaultshadercache = false;
String GLPipeline::defaultshadercachedir;

GLPipeline::ProgUniforms::ProgUniforms()
{
	for(int i = 0; i < 32; i++) {
		ulightdir[i] = -1;
		ulightcol[i] = -1;
	}
}

const GLPipeline::ProgUniforms& GLPipeline::GetProgUniforms(GLuint prog)
{
	int i = progcache.Find(prog);
	if(i >= 0)
		return progcache[i];

	ProgUniforms& pu = progcache.Add(prog);
	if(!prog)
		return pu;

	pu.umodelview    = glGetUniformLocation(prog, "uModelView");
	pu.uprojection   = glGetUniformLocation(prog, "uProjection");
	pu.unormalmatrix = glGetUniformLocation(prog, "uNormalMatrix");
	pu.ulightcount   = glGetUniformLocation(prog, "uLightCount");
	pu.uusetex       = glGetUniformLocation(prog, "uUseTex");
	pu.udrawwire     = glGetUniformLocation(prog, "uDrawWire");
	pu.utex          = glGetUniformLocation(prog, "uTex");

	for(int j = 0; j < 32; j++) {
		pu.ulightdir[j] = glGetUniformLocation(prog, ~Format("uLightDir[%d]", j));
		pu.ulightcol[j] = glGetUniformLocation(prog, ~Format("uLightCol[%d]", j));
	}

	return pu;
}

GLint GLPipeline::GetCustomUniform(GLuint prog, const String& name)
{
	if(!prog)
		return -1;

	int pi = progcache.Find(prog);
	if(pi < 0) {
		GetProgUniforms(prog);
		pi = progcache.Find(prog);
	}

	ProgUniforms& pu = progcache[pi];
	int ci = pu.custom.Find(name);
	if(ci >= 0)
		return pu.custom[ci];

	GLint loc = glGetUniformLocation(prog, ~name);
	pu.custom.Add(name, loc);
	return loc;
}

void GLPipeline::InvalidateProgram(GLuint prog)
{
	int i = progcache.Find(prog);
	if(i >= 0)
		progcache.Remove(i);
}

namespace {

String ResolveShaderCacheDir(const String& dir)
{
	return Nvl(dir, Nvl(GLPipeline::defaultshadercachedir, AppendFileName(GetTempDirectory(), "SculptorCtrlShaderCache")));
}

String GetShaderCachePath(const String& dir, const String& vsh, const String& fsh)
{
	Sha1Stream sha;
	sha.Put(vsh); sha.Put("", 1);
	sha.Put(fsh); sha.Put("", 1);

	if(const char* vnd = (const char*) glGetString(GL_VENDOR))
		sha.Put(vnd, (int) strlen(vnd) + 1);
	if(const char* ren = (const char*) glGetString(GL_RENDERER))
		sha.Put(ren, (int) strlen(ren) + 1);
	if(const char* ver = (const char*) glGetString(GL_VERSION))
		sha.Put(ver, (int) strlen(ver) + 1);
	
	return AppendFileName(ResolveShaderCacheDir(dir), sha.FinishString() + ".bin");
}

void ClearShaderCacheDir(const String& dir)
{
	String path = ResolveShaderCacheDir(dir);
	if(!DirectoryExists(path))
		return;

	for(FindFile ff(AppendFileName(path, "*.bin")); ff; ff.Next())
		if(ff.IsFile())
			DeleteFile(ff.GetPath());
}

bool SaveProgram(Stream& s, GLuint prog)
{
#ifdef GL_PROGRAM_BINARY_RETRIEVABLE_HINT
	if(!glGetProgramBinary)
		return false;

	GLint len = 0;
	glGetProgramiv(prog, GL_PROGRAM_BINARY_LENGTH, &len);
	if(len <= 0)
		return false;

	while(glGetError() != GL_NO_ERROR)
		; // NOOP

	Buffer<byte> buf(len);
	GLenum fmt = 0;
	GLsizei wrt = 0;
	glGetProgramBinary(prog, len, &wrt, &fmt, buf);
	if(wrt <= 0 || wrt > len || glGetError() != GL_NO_ERROR)
		return false;

	int ver = 1;
	dword f = (dword) fmt;
	int sz = (int) wrt;

	s.Magic(0x42474353); // "SCGB"
	s / ver;
	s % f % sz;
	s.SerializeRaw(buf, sz);
	return !s.IsError();
#else
	return false;
#endif
}

GLuint LoadProgram(Stream& s)
{
#ifdef GL_PROGRAM_BINARY_RETRIEVABLE_HINT
	if(!glProgramBinary)
		return 0;

	int ver = 1;
	dword fmt = 0;
	int sz = 0;

	s.Magic(0x42474353); // "SCGB"
	s / ver;
	if(s.IsError() || ver != 1) {
		s.SetError();
		return 0;
	}

	s % fmt % sz;
	if(s.IsError() || sz <= 0 || sz > s.GetLeft()) {
		s.SetError();
		return 0;
	}

	Buffer<byte> buf(sz);
	s.SerializeRaw(buf, sz);
	if(s.IsError())
		return 0;

	while(glGetError() != GL_NO_ERROR)
		; // NOOP

	GLuint prog = glCreateProgram();
	glProgramBinary(prog, (GLenum)fmt, buf, sz);

	int pok = 0;
	glGetProgramiv(prog, GL_LINK_STATUS, &pok);
	if(!pok || glGetError() != GL_NO_ERROR) {
		glDeleteProgram(prog);
		return 0;
	}

	return prog;
#else
	return 0;
#endif
}

bool SyncColorTarget(GLuint& fbo, bool& dirty, GLuint& tex, GLuint& depth, Size& cursz, Size reqsz)
{
	bool needtex = (cursz != reqsz || !tex || !depth);
	if(!needtex && fbo && !dirty)
		return false;

	if(needtex) {
		if(tex)
			glDeleteTextures(1, &tex);

		if(depth)
			glDeleteRenderbuffers(1, &depth);

		glGenTextures(1, &tex);
		glBindTexture(GL_TEXTURE_2D, tex);
		glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA8, reqsz.cx, reqsz.cy, 0, GL_RGBA, GL_UNSIGNED_BYTE, nullptr);
		glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
		glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
		glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
		glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);

		glGenRenderbuffers(1, &depth);
		glBindRenderbuffer(GL_RENDERBUFFER, depth);
		glRenderbufferStorage(GL_RENDERBUFFER, GL_DEPTH24_STENCIL8, reqsz.cx, reqsz.cy);

		cursz = reqsz;
	}

	if(!fbo)
		glGenFramebuffers(1, &fbo);

	glBindFramebuffer(GL_FRAMEBUFFER, fbo);
	glFramebufferTexture2D(GL_FRAMEBUFFER, GL_COLOR_ATTACHMENT0, GL_TEXTURE_2D, tex, 0);
	glFramebufferRenderbuffer(GL_FRAMEBUFFER, GL_DEPTH_STENCIL_ATTACHMENT, GL_RENDERBUFFER, depth);
	dirty = false;
	return needtex;
}

void DrawFullscreenQuad(GLuint& quadvao, GLuint& quadvbo)
{
	if(!quadvbo) {
		static const float qd[] = {
			-1.0f,  1.0f,  0.0f, 1.0f,
			-1.0f, -1.0f,  0.0f, 0.0f,
			 1.0f, -1.0f,  1.0f, 0.0f,
			-1.0f,  1.0f,  0.0f, 1.0f,
			 1.0f, -1.0f,  1.0f, 0.0f,
			 1.0f,  1.0f,  1.0f, 1.0f
		};
		glGenBuffers(1, &quadvbo);
		glBindBuffer(GL_ARRAY_BUFFER, quadvbo);
		glBufferData(GL_ARRAY_BUFFER, sizeof(qd), qd, GL_STATIC_DRAW);
		glBindBuffer(GL_ARRAY_BUFFER, 0);
	}

	if(!quadvao) {
		glGenVertexArrays(1, &quadvao);
		glBindVertexArray(quadvao);
		glBindBuffer(GL_ARRAY_BUFFER, quadvbo);
		glVertexAttribPointer(0, 2, GL_FLOAT, GL_FALSE, 4 * sizeof(float), (void*) 0);
		glEnableVertexAttribArray(0);
		glVertexAttribPointer(2, 2, GL_FLOAT, GL_FALSE, 4 * sizeof(float), (void*)(2 * sizeof(float)));
		glEnableVertexAttribArray(2);
		glBindBuffer(GL_ARRAY_BUFFER, 0);
		glBindVertexArray(0);
	}

	glBindVertexArray(quadvao);
	glDrawArrays(GL_TRIANGLES, 0, 6);
	glBindVertexArray(0);
}

void UploadPostUniforms(GLuint prog, const GLPipeline& pl)
{
	for(const auto& [key, val] : ~pl.floats) {
		GLint loc = GLPipeline::GetCustomUniform(prog, key);
		if(loc >= 0)
			glUniform1f(loc, val);
	}
	for(const auto& [key, pt] : ~pl.vec3s) {
		GLint loc = GLPipeline::GetCustomUniform(prog, key);
		if(loc >= 0)
			glUniform3f(loc, pt.x, pt.y, pt.z);
	}
	for(const auto& [key, c] : ~pl.rgbas) {
		GLint loc = GLPipeline::GetCustomUniform(prog, key);
		if(loc >= 0)
			glUniform4f(loc, c.r / 255.f, c.g / 255.f, c.b / 255.f, c.a / 255.f);
	}
}

void RenderOverlays(const Vector<GLPipeline::OverlayItem>& overlays, GLuint& overlayvao, Size viewsize, bool bilinear, bool culling)
{
	if(overlays.IsEmpty() || viewsize.cx <= 0 || viewsize.cy <= 0)
		return;

	Vector<int> ord;
	ord.SetCount(overlays.GetCount());
	for(int i = 0; i < ord.GetCount(); i++)
		ord[i] = i;

	// Depth sort overlays (cheap)
	StableSort(ord, [&](int a, int b) { return overlays[a].z > overlays[b].z; });

	glDisable(GL_CULL_FACE);

	glEnable(GL_DEPTH_TEST);	// Enable depth testing so tags obey 3D mesh occlusion
	glDepthFunc(GL_LEQUAL);		// Required so 2D HUDs at z = -1.0 pass the depth test
	glDepthMask(GL_FALSE);		// Prevent transparent overlay quads from occluding each other

	glEnable(GL_BLEND);
	glBlendFuncSeparate(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA, GL_ONE, GL_ONE_MINUS_SRC_ALPHA);

	static GLint utex = -1;
	static GLint urect = -1;
	static GLint uz = -1;

	if(!GLPipeline::overlayprog) {
		constexpr const char* vsrc = R"(
				#version 150 core
				in vec2 aPos;
				in vec2 aTex;
				uniform vec4 uRect;
				uniform float uZ;
				out vec2 vTex;
				void main()
				{
					gl_Position = vec4(uRect.xy + aPos * uRect.zw, uZ, 1.0);
					vTex = aTex;
				}
		)";
		constexpr const char* fsrc = R"(
				#version 150 core
				in  vec2 vTex;
				out vec4 FragColor;
				uniform sampler2D uTex;
				void main()
				{
					FragColor = texture(uTex, vTex);
				}
		)";
		GLuint vs = glCreateShader(GL_VERTEX_SHADER);
		glShaderSource(vs, 1, &vsrc, nullptr);
		glCompileShader(vs);
		GLuint fs = glCreateShader(GL_FRAGMENT_SHADER);
		glShaderSource(fs, 1, &fsrc, nullptr);
		glCompileShader(fs);

		GLPipeline::overlayprog = glCreateProgram();
		glAttachShader(GLPipeline::overlayprog, vs);
		glAttachShader(GLPipeline::overlayprog, fs);
		glBindAttribLocation(GLPipeline::overlayprog, 0, "aPos");
		glBindAttribLocation(GLPipeline::overlayprog, 1, "aTex");
		glLinkProgram(GLPipeline::overlayprog);

		glDeleteShader(vs);
		glDeleteShader(fs);

		utex  = glGetUniformLocation(GLPipeline::overlayprog, "uTex");
		urect = glGetUniformLocation(GLPipeline::overlayprog, "uRect");
		uz    = glGetUniformLocation(GLPipeline::overlayprog, "uZ");
	}

	if(!GLPipeline::overlayvbo) {
		static const float qd[] = {
			0.0f, 1.0f,  0.0f, 1.0f,
			0.0f, 0.0f,  0.0f, 0.0f,
			1.0f, 0.0f,  1.0f, 0.0f,
			0.0f, 1.0f,  0.0f, 1.0f,
			1.0f, 0.0f,  1.0f, 0.0f,
			1.0f, 1.0f,  1.0f, 1.0f
		};
		glGenBuffers(1, &GLPipeline::overlayvbo);
		glBindBuffer(GL_ARRAY_BUFFER, GLPipeline::overlayvbo);
		glBufferData(GL_ARRAY_BUFFER, sizeof(qd), qd, GL_STATIC_DRAW);
		glBindBuffer(GL_ARRAY_BUFFER, 0);
	}

	if(!overlayvao) {
		glGenVertexArrays(1, &overlayvao);
		glBindVertexArray(overlayvao);
		glBindBuffer(GL_ARRAY_BUFFER, GLPipeline::overlayvbo);
		glVertexAttribPointer(0, 2, GL_FLOAT, GL_FALSE, 4 * sizeof(float), (void*) 0);
		glEnableVertexAttribArray(0);
		glVertexAttribPointer(1, 2, GL_FLOAT, GL_FALSE, 4 * sizeof(float), (void*)(2 * sizeof(float)));
		glEnableVertexAttribArray(1);
		glBindBuffer(GL_ARRAY_BUFFER, 0);
		glBindVertexArray(0);
	}

	glUseProgram(GLPipeline::overlayprog);
	glActiveTexture(GL_TEXTURE0);
	if(utex >= 0)
		glUniform1i(utex, 0);

	glBindVertexArray(overlayvao);

	float invx = 2.0f / viewsize.cx;
	float invy = 2.0f / viewsize.cy;

	for(int idx : ord) {
		const GLPipeline::OverlayItem& ov = overlays[idx];
		if(ov.img.IsEmpty())
			continue;

		int64 serial = ov.img.GetSerialId();
		int tix = GLPipeline::texturecache.Find(serial);
		GLuint tex = 0;

		if(tix < 0) {
			glGenTextures(1, &tex);
			glBindTexture(GL_TEXTURE_2D, tex);
			glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA, ov.img.GetWidth(), ov.img.GetHeight(), 0, GL_BGRA, GL_UNSIGNED_BYTE, ~ov.img);
			GLPipeline::texturecache.Add(serial, tex);
		}
		else {
			tex = GLPipeline::texturecache[tix];
			glBindTexture(GL_TEXTURE_2D, tex);
		}

		glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, bilinear ? GL_LINEAR : GL_NEAREST);
		glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, bilinear ? GL_LINEAR : GL_NEAREST);
		glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
		glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);

		Size isz = ov.img.GetSize();
		float x0 = ov.pos.x * invx - 1.0f;
		float y0 = 1.0f - ov.pos.y * invy;
		float w  = isz.cx * invx;
		float h  = -isz.cy * invy;
		float z  = clamp(ov.z, -1.0f, 1.0f);

		if(urect >= 0)
			glUniform4f(urect, x0, y0, w, h);
		if(uz >= 0)
			glUniform1f(uz, z);

		glDrawArrays(GL_TRIANGLES, 0, 6);
	}

	glBindVertexArray(0);
	glUseProgram(0);
	glDisable(GL_BLEND);
	glDepthFunc(GL_LESS);
	glDepthMask(GL_TRUE); // Restore depth mask
	glEnable(GL_DEPTH_TEST);

	if(culling)
		glEnable(GL_CULL_FACE);
}

}

GLPipeline::GLPipeline()
: shadercache(Null)
, curprogram(0)
, viewsize(0, 0)
, fbotex(0)
, fbodepth(0)
, fbosize(0, 0)
, msaacolor(0)
, msaadepth(0)
, msaasize(0, 0)
, fbosamples(0)
, posttex(0)
, postdepth(0)
, postsize(0, 0)
, quadvbo(0)
, culling(true)
, wireframe(false)
, shading(true)
, alphablend(false)
, bilinear(false)
, mipmap(false)
{
	projection = MatrixGL::Identity();
	modelview = MatrixGL::Identity();
}

GLPipeline::~GLPipeline()
{
	if(GetCurrentGLContext())
		DestroyGL();
}

bool GLPipeline::HasGLResources() const
{
	return !ctxobjects.IsEmpty()
	    || fbotex
	    || fbodepth
		|| msaacolor
		|| msaadepth
		|| posttex
		|| postdepth
		|| quadvbo;
}

void GLPipeline::DestroyContextGL(int64 ctx)
{
	int i = ctxobjects.Find(ctx);
	if(i < 0)
		return;

	ContextObjects& co = ctxobjects[i];
	if(co.fboid)
		glDeleteFramebuffers(1, &co.fboid);
	if(co.msaafbo)
		glDeleteFramebuffers(1, &co.msaafbo);
	if(co.postfbo)
		glDeleteFramebuffers(1, &co.postfbo);
	if(co.quadvao)
		glDeleteVertexArrays(1, &co.quadvao);
	if(co.overlayvao)
		glDeleteVertexArrays(1, &co.overlayvao);

	ctxobjects.Remove(i);
}

void GLPipeline::DestroyGL()
{
	if(int64 ctx = GetCurrentGLContext())
		DestroyContextGL(ctx);

	if(fbotex)
		glDeleteTextures(1, &fbotex);
	
	if(fbodepth)
		glDeleteRenderbuffers(1, &fbodepth);

	if(msaacolor)
		glDeleteRenderbuffers(1, &msaacolor);
	
	if(msaadepth)
		glDeleteRenderbuffers(1, &msaadepth);

	if(posttex)
		glDeleteTextures(1, &posttex);
	
	if(postdepth)
		glDeleteRenderbuffers(1, &postdepth);

	if(quadvbo)
		glDeleteBuffers(1, &quadvbo);

	ctxobjects.Clear();
	fbotex = fbodepth = 0;
	fbosize = Size(0, 0);
	msaacolor = msaadepth = 0;
	msaasize = Size(0, 0);
	fbosamples = 0;
	posttex = postdepth = 0;
	postsize = Size(0, 0);
	quadvbo = 0;
}

void GLPipeline::Init()
{
	if(!defprogram) {
		extern const char *scgl_def_vertex_shader, *scgl_def_fragment_shader;
		defprogram = CompileProg(scgl_def_vertex_shader, scgl_def_fragment_shader);
	}
}

void GLPipeline::Clear()
{
	lights.Clear();
	overlays.Clear();
	modelviewstack.Clear();
	floats.Clear();
	vec3s.Clear();
	rgbas.Clear();
	curprogram = 0;
	modelview = MatrixGL::Identity();
}

void GLPipeline::Reset()
{
	overlays.Trim(0);
	modelviewstack.Trim(0);
	floats.Trim(0);
	vec3s.Trim(0);
	rgbas.Trim(0);
}

void GLPipeline::Begin(Size sz)
{
	viewsize = sz;
	modelview = MatrixGL::Identity();
	modelviewstack.Clear();
	overlays.Clear();

	if(postprogram) {
		int64 ctx = GetCurrentGLContext();
		ContextObjects& co = ctxobjects.GetAdd(ctx);
		if(SyncColorTarget(co.fboid, co.fbodirty, fbotex, fbodepth, fbosize, sz)) {
			for(ContextObjects& o : ctxobjects)
				if(&o != &co && o.fboid)
					o.fbodirty = true;
		}
		glBindFramebuffer(GL_FRAMEBUFFER, co.fboid);
	}
}

void GLPipeline::End(Size sz)
{
	int64 ctx = GetCurrentGLContext();
	ContextObjects& co = ctxobjects.GetAdd(ctx);

	if(postprogram) {
		glBindFramebuffer(GL_FRAMEBUFFER, 0);
		glDisable(GL_DEPTH_TEST);
		glDisable(GL_BLEND);
		glPolygonMode(GL_FRONT_AND_BACK, GL_FILL);
		glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);

		glUseProgram(postprogram);

		const ProgUniforms& pu = GetProgUniforms(postprogram);
		glActiveTexture(GL_TEXTURE0);
		glBindTexture(GL_TEXTURE_2D, fbotex);
		if(pu.utex >= 0)
			glUniform1i(pu.utex, 0);

		UploadPostUniforms(postprogram, *this);

		DrawFullscreenQuad(co.quadvao, quadvbo);
		glUseProgram(0);
	}

	if(!overlays.IsEmpty()) {
		if(sz.cx <= 0 || sz.cy <= 0)
			return;

		if(postprogram && co.fboid) {
			glBindFramebuffer(GL_READ_FRAMEBUFFER, co.fboid);
			glBindFramebuffer(GL_DRAW_FRAMEBUFFER, 0);
			glBlitFramebuffer(0, 0, sz.cx, sz.cy, 0, 0, sz.cx, sz.cy, GL_DEPTH_BUFFER_BIT, GL_NEAREST);
			glBindFramebuffer(GL_FRAMEBUFFER, 0);
			glGetError();
		}

		RenderOverlays(overlays, co.overlayvao, sz, bilinear, culling);
	}
}

Size GLPipeline::BeginOffscreen(Size sz, int msaa)
{
	GLint maxrb = 0, maxtx = 0;
	glGetIntegerv(GL_MAX_RENDERBUFFER_SIZE, &maxrb);
	glGetIntegerv(GL_MAX_TEXTURE_SIZE, &maxtx);
	int maxdim = min(maxrb > 0 ? (int)maxrb : 4096, maxtx > 0 ? (int)maxtx : 4096);
	if(maxdim > 0 && (sz.cx > maxdim || sz.cy > maxdim)) {
		double s = min((double)maxdim / sz.cx, (double)maxdim / sz.cy);
		sz.cx = max(1, (int)(sz.cx * s));
		sz.cy = max(1, (int)(sz.cy * s));
	}

	viewsize = sz;
	modelview = MatrixGL::Identity();
	modelviewstack.Clear();
	overlays.Clear();

	int64 ctx = GetCurrentGLContext();
	ContextObjects& co = ctxobjects.GetAdd(ctx);

	if(SyncColorTarget(co.fboid, co.fbodirty, fbotex, fbodepth, fbosize, sz)) {
		for(ContextObjects& o : ctxobjects)
			if(&o != &co && o.fboid)
				o.fbodirty = true;
	}
	if(glCheckFramebufferStatus(GL_FRAMEBUFFER) != GL_FRAMEBUFFER_COMPLETE)
		return Size(0, 0);

	int maxsmp = 1;
	glGetIntegerv(GL_MAX_SAMPLES, &maxsmp);
	int smp = clamp(msaa, 1, max(1, maxsmp));

	if(smp > 1) {
		bool needmsaa = (!msaacolor || !msaadepth || fbosamples != smp || msaasize != sz);
		if(needmsaa) {
			if(msaacolor)
				glDeleteRenderbuffers(1, &msaacolor);
			if(msaadepth)
				glDeleteRenderbuffers(1, &msaadepth);

			glGenRenderbuffers(1, &msaacolor);
			glBindRenderbuffer(GL_RENDERBUFFER, msaacolor);
			glRenderbufferStorageMultisample(GL_RENDERBUFFER, smp, GL_RGBA8, sz.cx, sz.cy);

			glGenRenderbuffers(1, &msaadepth);
			glBindRenderbuffer(GL_RENDERBUFFER, msaadepth);
			glRenderbufferStorageMultisample(GL_RENDERBUFFER, smp, GL_DEPTH24_STENCIL8, sz.cx, sz.cy);

			msaasize = sz;
			fbosamples = smp;
			co.msaadirty = true;
			for(ContextObjects& o : ctxobjects)
				if(&o != &co && o.msaafbo)
					o.msaadirty = true;
		}

		if(!co.msaafbo || co.msaadirty) {
			if(!co.msaafbo)
				glGenFramebuffers(1, &co.msaafbo);
			glBindFramebuffer(GL_FRAMEBUFFER, co.msaafbo);
			glFramebufferRenderbuffer(GL_FRAMEBUFFER, GL_COLOR_ATTACHMENT0, GL_RENDERBUFFER, msaacolor);
			glFramebufferRenderbuffer(GL_FRAMEBUFFER, GL_DEPTH_STENCIL_ATTACHMENT, GL_RENDERBUFFER, msaadepth);
			co.msaadirty = false;

			if(glCheckFramebufferStatus(GL_FRAMEBUFFER) != GL_FRAMEBUFFER_COMPLETE) {
				glDeleteFramebuffers(1, &co.msaafbo);
				glDeleteRenderbuffers(1, &msaacolor);
				glDeleteRenderbuffers(1, &msaadepth);
				co.msaafbo = msaacolor = msaadepth = 0;
				msaasize = Size(0, 0);
				smp = 1;
				fbosamples = 1;
			}
		}
	}

	if(smp > 1 && co.msaafbo) {
		glEnable(GL_MULTISAMPLE);
		glBindFramebuffer(GL_FRAMEBUFFER, co.msaafbo);
	}
	else {
		fbosamples = 1;
		glDisable(GL_MULTISAMPLE);
		glBindFramebuffer(GL_FRAMEBUFFER, co.fboid);
	}

	return sz;
}

Image GLPipeline::EndOffscreen(bool transparent)
{
	Size sz = fbosize;
	int64 ctx = GetCurrentGLContext();
	int ci = ctxobjects.Find(ctx);
	if(sz.cx <= 0 || sz.cy <= 0 || ci < 0)
		return Image();

	ContextObjects& co = ctxobjects[ci];
	if(!co.fboid)
		return Image();

	if(fbosamples > 1 && co.msaafbo) {
		glBindFramebuffer(GL_READ_FRAMEBUFFER, co.msaafbo);
		glBindFramebuffer(GL_DRAW_FRAMEBUFFER, co.fboid);
		glBlitFramebuffer(0, 0, sz.cx, sz.cy, 0, 0, sz.cx, sz.cy, GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT | GL_STENCIL_BUFFER_BIT, GL_NEAREST);
		glBindFramebuffer(GL_FRAMEBUFFER, co.fboid);
	}

	GLuint targetfbo = co.fboid;

	if(postprogram) {
		if(SyncColorTarget(co.postfbo, co.postdirty, posttex, postdepth, postsize, sz)) {
			for(ContextObjects& o : ctxobjects)
				if(&o != &co && o.postfbo)
					o.postdirty = true;
		}
		targetfbo = co.postfbo;

		glBindFramebuffer(GL_FRAMEBUFFER, co.postfbo);
		glDisable(GL_DEPTH_TEST);
		glDisable(GL_BLEND);
		glPolygonMode(GL_FRONT_AND_BACK, GL_FILL);
		glClearColor(0.0f, 0.0f, 0.0f, 0.0f);
		glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);

		glUseProgram(postprogram);

		const ProgUniforms& pu = GetProgUniforms(postprogram);
		glActiveTexture(GL_TEXTURE0);
		glBindTexture(GL_TEXTURE_2D, fbotex);
		if(pu.utex >= 0)
			glUniform1i(pu.utex, 0);

		UploadPostUniforms(postprogram, *this);

		DrawFullscreenQuad(co.quadvao, quadvbo);
		glUseProgram(0);

		if(!overlays.IsEmpty()) {
			glBindFramebuffer(GL_READ_FRAMEBUFFER, co.fboid);
			glBindFramebuffer(GL_DRAW_FRAMEBUFFER, co.postfbo);
			glBlitFramebuffer(0, 0, sz.cx, sz.cy, 0, 0, sz.cx, sz.cy, GL_DEPTH_BUFFER_BIT, GL_NEAREST);
			glBindFramebuffer(GL_FRAMEBUFFER, co.postfbo);
		}
	}

	if(!overlays.IsEmpty()) {
		glBindFramebuffer(GL_FRAMEBUFFER, targetfbo);
		RenderOverlays(overlays, co.overlayvao, sz, bilinear, culling);
	}

	while(glGetError() != GL_NO_ERROR)
		;

	glBindFramebuffer(GL_READ_FRAMEBUFFER, targetfbo);
	glReadBuffer(GL_COLOR_ATTACHMENT0);
	glPixelStorei(GL_PACK_ALIGNMENT, 4);

	ImageBuffer ib(sz);
	glReadPixels(0, 0, sz.cx, sz.cy, GL_BGRA, GL_UNSIGNED_BYTE, (GLvoid*) ~ib);

	GLenum err = glGetError();
	glBindFramebuffer(GL_FRAMEBUFFER, 0);

	if(err != GL_NO_ERROR)
		return Image();

	Buffer<RGBA> tmp(sz.cx);
	for(int y = 0; y < sz.cy / 2; y++) {
		memcpy(tmp, ib[y], sz.cx * sizeof(RGBA));
		memcpy(ib[y], ib[sz.cy - 1 - y], sz.cx * sizeof(RGBA));
		memcpy(ib[sz.cy - 1 - y], tmp, sz.cx * sizeof(RGBA));
	}

	if(transparent) {
		for(RGBA& t : ib) {
			if(t.a == 0) {
				if(t.r || t.g || t.b)
					t.a = 255;
				else
					t = RGBAZero();
			}
			else if(t.a < 255) {
				t.r = (byte) ((t.r * t.a + 127) / 255);
				t.g = (byte) ((t.g * t.a + 127) / 255);
				t.b = (byte) ((t.b * t.a + 127) / 255);
			}
		}
		ib.SetKind(IMAGE_ALPHA);
	}
	else {
		for(RGBA& t : ib)
			t.a = 255;
		ib.SetKind(IMAGE_OPAQUE);
	}

	return Image(ib);
}

bool GLPipeline::IsShaderCacheEnabled() const
{
	return IsNull(shadercache) ? defaultshadercache : (bool)shadercache;
}

void GLPipeline::ClearDefaultShaderCache()
{
	ClearShaderCacheDir(defaultshadercachedir);
}

void GLPipeline::ClearShaderCache() const
{
	ClearShaderCacheDir(shadercachedir);
}

GLuint GLPipeline::CompileProg(const String& vsh, const String& fsh)
{
	return CompileProg(vsh, fsh, IsNull(shadercache) ? defaultshadercache : (bool)shadercache);
}

GLuint GLPipeline::CompileProg(const String& vsh, const String& fsh, bool cache)
{
	String path;
	if(cache) {
		path = GetShaderCachePath(shadercachedir, vsh, fsh);
		if(FileIn in(path); in) {
			if(GLuint cached = LoadProgram(in)) {
				LLOG("Loaded cached shader binary: " << path);
				return cached;
			}
		}
	}

	GLuint vs = glCreateShader(GL_VERTEX_SHADER);
	const char* vp = ~vsh;
	glShaderSource(vs, 1, &vp, nullptr);
	glCompileShader(vs);

	int vok;
	if(glGetShaderiv(vs, GL_COMPILE_STATUS, &vok); !vok) {
		char log[512];
		glGetShaderInfoLog(vs, 512, nullptr, log);
		LLOG("Vertex Shader Error:\n" << log);
		glDeleteShader(vs);
		return 0;
	}

	GLuint fs = glCreateShader(GL_FRAGMENT_SHADER);
	const char* fp = ~fsh;
	glShaderSource(fs, 1, &fp, nullptr);
	glCompileShader(fs);

	int fok;
	if(glGetShaderiv(fs, GL_COMPILE_STATUS, &fok); !fok) {
		char log[512];
		glGetShaderInfoLog(fs, 512, nullptr, log);
		LLOG("Fragment Shader Error:\n" << log);
		glDeleteShader(vs);
		glDeleteShader(fs);
		return 0;
	}

	GLuint prog = glCreateProgram();
	glAttachShader(prog, vs);
	glAttachShader(prog, fs);

	// Bind both short-names and long names for convenience
	glBindAttribLocation(prog, 0, "aPos");
	glBindAttribLocation(prog, 0, "position");

	glBindAttribLocation(prog, 1, "aNorm");
	glBindAttribLocation(prog, 1, "normal");

	glBindAttribLocation(prog, 2, "aTex");
	glBindAttribLocation(prog, 2, "texcoord");

	glBindAttribLocation(prog, 3, "aCol");
	glBindAttribLocation(prog, 3, "color");

#ifdef GL_PROGRAM_BINARY_RETRIEVABLE_HINT
	bool cancache = cache && glProgramParameteri && glGetProgramBinary;
	if(cancache) {
		GLint nf = 0;
		if(glGetIntegerv(GL_NUM_PROGRAM_BINARY_FORMATS, &nf); nf <= 0)
			cancache = false;
		else
			glProgramParameteri(prog, GL_PROGRAM_BINARY_RETRIEVABLE_HINT, GL_TRUE);
	}
#else
	bool cancache = false;
#endif

	glLinkProgram(prog);

	int pok;
	if(glGetProgramiv(prog, GL_LINK_STATUS, &pok); !pok) {
		char log[512];
		glGetProgramInfoLog(prog, 512, nullptr, log);
		LLOG("Shader Link Error:\n" << log);
		glDeleteProgram(prog);
		prog = 0;
	}
	else
	if(cancache) {
		RealizePath(path);
		String tmp = path + Format(".%08x%08x.tmp", (int) Random(), (int) Random());
		FileOut out(tmp);
		if(out && SaveProgram(out, prog)) {
			out.Close();
			if(!out.IsError()) {
				DeleteFile(path);
				if(!FileMove(tmp, path))
					DeleteFile(tmp);
			}
			else
				DeleteFile(tmp);
		}
		else {
			out.Close();
			DeleteFile(tmp);
		}
	}

	glDeleteShader(vs);
	glDeleteShader(fs);
	return prog;
}

}