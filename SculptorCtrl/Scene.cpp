#include "SculptorCtrl.h"

#define LLOG(x) // RLOG("GLScene: " << x)

namespace Upp {

GLScene::GLScene(GLPipeline& pipeline)
: glpipeline(pipeline)
{
}

Size GLScene::GetSize() const
{
	return glpipeline.viewsize;
}

GLScene& GLScene::Cull(bool b)
{
	glpipeline.culling = b;
	return *this;
}

bool GLScene::IsCulling() const
{
	return glpipeline.culling;
}

GLScene& GLScene::Wireframe(bool b)
{
	glpipeline.wireframe = b;
	return *this;
}

bool GLScene::IsWireFrame() const
{
	return glpipeline.wireframe;
}

GLScene& GLScene::Shading(bool b)
{
	glpipeline.shading = b;
	return *this;
}

bool GLScene::IsShading() const
{
	return glpipeline.shading;
}

GLScene& GLScene::AlphaBlend(bool b)
{
	glpipeline.alphablend = b;
	return *this;
}

bool GLScene::IsAlphaBlending() const
{
	return glpipeline.alphablend;
}

GLScene& GLScene::Bilinear(bool b)
{
	glpipeline.bilinear = b;
	return *this;
}

bool GLScene::IsBilinear() const
{
	return glpipeline.bilinear;
}

GLScene& GLScene::MipMap(bool b)
{
	glpipeline.mipmap = b;
	return *this;
}

bool GLScene::IsMipMapping() const
{
	return glpipeline.mipmap;
}

void GLScene::Frustum(const Rectf& v, float fnear, float ffar)
{
	glpipeline.projection = MatrixGL::Frustum(v, fnear, ffar);
}

void GLScene::Perspective(float fov, float aspect, float znear, float zfar)
{
	glpipeline.projection = MatrixGL::Perspective(fov, aspect, znear, zfar);
}

void GLScene::Orthographic(const Rectf& view, float znear, float zfar)
{
	glpipeline.projection = MatrixGL::Orthographic(view, znear, zfar);
}

void GLScene::Isometric(const Rectf& view, float fnear, float ffar)
{
	glpipeline.projection = MatrixGL::Isometric(view, fnear, ffar);
}

void GLScene::Isometric(float zoom, float aspectratio, float fnear, float ffar)
{
	glpipeline.projection = MatrixGL::Isometric(zoom, aspectratio, fnear, ffar);
}

void GLScene::LookAt(const Point3D& eye, const Point3D& center, const Point3D& up)
{
	glpipeline.modelview *= MatrixGL::LookAt(eye, center, up);
}

void GLScene::PushMatrix()
{
	glpipeline.modelviewstack.Add(glpipeline.modelview);
}

void GLScene::PopMatrix()
{
	if(glpipeline.modelviewstack.GetCount()) {
		glpipeline.modelview = glpipeline.modelviewstack.Top();
		glpipeline.modelviewstack.Drop();
	}
}

GLScene& GLScene::Identity()
{
	glpipeline.modelview = MatrixGL::Identity();
	return *this;
}

GLScene& GLScene::Translate(float x, float y, float z)
{
	glpipeline.modelview *= MatrixGL::Translation(x, y, z);
	return *this;
}

GLScene& GLScene::Translate(const Point3D& p)
{
	return Translate(p.x, p.y, p.z);
}

GLScene& GLScene::Rotate(float rx, float ry, float rz)
{
	glpipeline.modelview *= MatrixGL::Rotation(rx, ry, rz);
	return *this;
}

GLScene& GLScene::Rotate(const Point3D& p)
{
	return Rotate(p.x, p.y, p.z);
}

GLScene& GLScene::Rotate(const Quaternion& q)
{
	glpipeline.modelview *= q.GetMatrixGL();
	return *this;
}

GLScene& GLScene::Scale(float sx, float sy, float sz)
{
	glpipeline.modelview *= MatrixGL::Scale(sx, sy, sz);
	return *this;
}

GLScene& GLScene::Scale(const Point3D& p)
{
	return Scale(p.x, p.y, p.z);
}

GLScene& GLScene::Scale(float scale)
{
	glpipeline.modelview *= MatrixGL::Scale(scale);
	return *this;
}

void GLScene::SetLight(const Point3D& dir, const RGBA& color)
{
	glpipeline.lights.Clear();
	AddLight(dir, color);
}

GLScene& GLScene::AddLight(const Point3D& dir, const RGBA& color)
{
	GLPipeline::LightSource& l = glpipeline.lights.Add();
	l.dir = dir.Normalized();
	l.color = color;
	return *this;
}

void GLScene::ClearLights()
{
	glpipeline.lights.Clear();
}

GLScene& GLScene::AddOverlay(const Point& pos_, const Image& img, GLScene::Overlay align, float z)
{
	Point pos = pos_;
	Size isz = img.GetSize();

	switch(align) {
	case Overlay::TopCenter:
		pos.x -= isz.cx / 2;
		break;
	case Overlay::TopRight:
		pos.x -= isz.cx;
		break;
	case Overlay::Center:
		pos.x -= isz.cx / 2;
		pos.y -= isz.cy / 2;
		break;
	case Overlay::BottomLeft:
		pos.y -= isz.cy;
		break;
	case Overlay::BottomCenter:
		pos.x -= isz.cx / 2;
		pos.y -= isz.cy;
		break;
	case Overlay::BottomRight:
		pos.x -= isz.cx;
		pos.y -= isz.cy;
		break;
	case Overlay::TopLeft:
	default:
		break;
	}

	GLPipeline::OverlayItem& o = glpipeline.overlays.Add();
	o.pos = pos;
	o.img = img;
	o.z = z;
	return *this;
}

GLScene& GLScene::AddOverlay(int x, int y, const Image& img, GLScene::Overlay align, float z)
{
	return AddOverlay(Point(x, y), img, align, z);
}

GLScene& GLScene::AddOverlay(const Point3D& pos, Size viewsize, const Image& img, GLScene::Overlay align, bool ztest)
{
	MatrixGL mvp = glpipeline.projection * glpipeline.modelview;
	Point3D ndc = pos * mvp;

	if(ndc.z < -1.0f || ndc.z > 1.0f)
		return *this;

	if(ndc.x < -1.2f || ndc.x > 1.2f || ndc.y < -1.2f || ndc.y > 1.2f)
		return *this;

	int sx = (int)((ndc.x + 1.0f) * 0.5f * viewsize.cx);
	int sy = (int)((1.0f - (ndc.y + 1.0f) * 0.5f) * viewsize.cy);

	if(!ztest)
		return AddOverlay(Point(sx, sy), img, align, -1.0f);

	// Apply a 0.005f depth bias to prevent the quad from slicing into the mesh
	return AddOverlay(Point(sx, sy), img, align, max(-1.0f, ndc.z - 0.005f));
}

GLScene& GLScene::AddOverlay(float x, float y, float z, Size viewsize, const Image& img, GLScene::Overlay align, bool ztest)
{
	return AddOverlay(Point3D(x, y, z), viewsize, img, align, ztest);
}

GLScene& GLScene::AddOverlay(const Point3D& pos, const Image& img, GLScene::Overlay align, bool ztest)
{
	return AddOverlay(pos, glpipeline.viewsize, img, align, ztest);
}

void GLScene::ClearOverlays()
{
	glpipeline.overlays.Clear();
}

Ray3D GLScene::ScreenToRay(Point p, Size viewsize, const MatrixGL& projection, const MatrixGL& modelview)
{
	return Ray3D::UnProject(Pointf(p), Rectf(Sizef(viewsize)), projection, modelview);
}

Ray3D GLScene::ScreenToRay(Point p, Size viewsize) const
{
	return ScreenToRay(p, viewsize, glpipeline.projection, glpipeline.modelview);
}

Ray3D::Hit GLScene::Pick(Point p, Size viewsize, const ModelGL& model, bool backface) const
{
	return model.Intersect(ScreenToRay(p, viewsize), backface);
}

Ray3D::Hit GLScene::Pick(Point p, Size viewsize, const ModelGL& model, const MatrixGL& transform, bool backface) const
{
	return model.Intersect(ScreenToRay(p, viewsize), transform, backface);
}

bool GLScene::HitTest(Point p, Size viewsize, const ModelGL& model, bool backface) const
{
	return model.HitTest(ScreenToRay(p, viewsize), backface);
}

bool GLScene::HitTest(Point p, Size viewsize, const ModelGL& model, const MatrixGL& transform, bool backface) const
{
	return model.HitTest(ScreenToRay(p, viewsize), transform, backface);
}

void GLScene::Uniform(const String& name, float v)
{
	glpipeline.floats.GetAdd(name) = v;
}

void GLScene::Uniform(const String& name, const Point3D& v)
{
	glpipeline.vec3s.GetAdd(name) = v;
}

void GLScene::Uniform(const String& name, const RGBA& v)
{
	glpipeline.rgbas.GetAdd(name) = v;
}

void GLScene::UseShader(const String& name)
{
	if(name.IsEmpty()) {
		glpipeline.curprogram = 0;
	}
	else {
		int i = glpipeline.userprograms.Find(name);
		if(i >= 0)
			glpipeline.curprogram = glpipeline.userprograms[i];
		else
			glpipeline.curprogram = 0;
	}
}

void GLScene::ClearBuffer(const RGBA& c)
{
	glClearDepth(1);
	glClearColor(c.r / 255.0f, c.g / 255.0f, c.b / 255.0f, c.a / 255.0f);
	glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT | GL_STENCIL_BUFFER_BIT);
}

void GLScene::Clear()
{
	glpipeline.Clear();
}

void GLScene::Reset()
{
	glpipeline.Reset();
}

Image GLScene::GetImage(Size sz)
{
	while(glGetError() != GL_NO_ERROR)
		;

	ImageBuffer ib(sz);
	glReadPixels(0, 0, sz.cx, sz.cy, GL_BGRA, GL_UNSIGNED_BYTE, (GLvoid*) ~ib);

	if(glGetError() != GL_NO_ERROR)
		return Image();

	Buffer<RGBA> tmp(sz.cx);
	for(int y = 0; y < sz.cy / 2; y++) {
		memcpy(tmp, ib[y], sz.cx * sizeof(RGBA));
		memcpy(ib[y], ib[sz.cy - 1 - y], sz.cx * sizeof(RGBA));
		memcpy(ib[sz.cy - 1 - y], tmp, sz.cx * sizeof(RGBA));
	}

	for(RGBA& t : ib)
		t.a = 255;

	return Image(ib);
}

void GLScene::Render(ModelGL& model)
{
	if(!model.compiled)
		model.Compile();

	if(!model.vertexbuffer)
		return;

	glEnable(GL_DEPTH_TEST);

	GLuint prog = glpipeline.curprogram ? glpipeline.curprogram : glpipeline.defprogram;
	glUseProgram(prog);

	const GLPipeline::ProgUniforms& pu = GLPipeline::GetProgUniforms(prog);

	if(pu.umodelview >= 0)
		glUniformMatrix4fv(pu.umodelview, 1, GL_FALSE, &glpipeline.modelview.x.x);
	if(pu.uprojection >= 0)
		glUniformMatrix4fv(pu.uprojection, 1, GL_FALSE, &glpipeline.projection.x.x);

	if(pu.unormalmatrix >= 0) {
		MatrixGL nmat = glpipeline.modelview.Inverse();
		glUniformMatrix4fv(pu.unormalmatrix, 1, GL_TRUE, &nmat.x.x);
	}

	int lightcount = min(glpipeline.lights.GetCount(), 32);
	if(pu.ulightcount >= 0)
		glUniform1i(pu.ulightcount, lightcount);

	for(int i = 0; i < lightcount; i++) {
		if(pu.ulightdir[i] >= 0)
			glUniform3f(pu.ulightdir[i], glpipeline.lights[i].dir.x, glpipeline.lights[i].dir.y, glpipeline.lights[i].dir.z);
		if(pu.ulightcol[i] >= 0)
			glUniform4f(pu.ulightcol[i], glpipeline.lights[i].color.r / 255.f, glpipeline.lights[i].color.g / 255.f, glpipeline.lights[i].color.b / 255.f, 1.0f);
	}

	for(const auto& [key, val] : ~glpipeline.floats) {
		GLint loc = GLPipeline::GetCustomUniform(prog, key);
		if(loc >= 0)
			glUniform1f(loc, val);
	}

	for(const auto& [key, pt] : ~glpipeline.vec3s) {
		GLint loc = GLPipeline::GetCustomUniform(prog, key);
		if(loc >= 0)
			glUniform3f(loc, pt.x, pt.y, pt.z);
	}

	for(const auto& [key, c] : ~glpipeline.rgbas) {
		GLint loc = GLPipeline::GetCustomUniform(prog, key);
		if(loc >= 0)
			glUniform4f(loc, c.r / 255.f, c.g / 255.f, c.b / 255.f, c.a / 255.f);
	}

	if(pu.utex >= 0)
		glUniform1i(pu.utex, 0);

	glBindVertexArray(model.GetVAO());

	GLint utx = pu.uusetex;
	GLint dwr = pu.udrawwire;

	// Reusable draw loop for handling multi-pass execution
	auto draw = [&](bool alphapass, bool allbatches) {
		for(const ModelGL::Batch& b : model.batches) {
			if(!allbatches && b.alpha != alphapass)
				continue;
			bool usetex = false;
			if(b.textureid != 0) {
				if(int i = GLPipeline::texturecache.Find(b.textureid); i >= 0) {
					glActiveTexture(GL_TEXTURE0);
					GLuint tid = (GLuint) GLPipeline::texturecache[i];
					glBindTexture(GL_TEXTURE_2D, tid);
					glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, glpipeline.mipmap ? GL_LINEAR_MIPMAP_LINEAR : (glpipeline.bilinear ? GL_LINEAR : GL_NEAREST));
					glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, glpipeline.bilinear ? GL_LINEAR : GL_NEAREST);
					glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_REPEAT);
					glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_REPEAT);
					usetex = true;
				}
			}
			if(utx >= 0)
				glUniform1i(utx, usetex ? 1 : 0);
			glDrawElements(GL_TRIANGLES, b.count, GL_UNSIGNED_INT, (void*)(intptr_t)(b.offset * sizeof(int)));
		}
	};

	bool shading = glpipeline.shading;
	bool wireframe = glpipeline.wireframe;

	if(!shading && !wireframe)
		shading = true;

	auto dps = [&](bool alphapass, bool allbatches) {
		if(shading) { // Pass 1: Solid shading
			glPolygonMode(GL_FRONT_AND_BACK, GL_FILL);
			if(wireframe) {
				glEnable(GL_POLYGON_OFFSET_FILL);
				glPolygonOffset(1.0f, 1.0f);
			}
			if(dwr >= 0)
				glUniform1i(dwr, 0);
			draw(alphapass, allbatches);
			if(wireframe)
				glDisable(GL_POLYGON_OFFSET_FILL);
		}
		if(wireframe) { // Pass 2: Wireframe edges
			glPolygonMode(GL_FRONT_AND_BACK, GL_LINE);
			if(dwr >= 0)
				glUniform1i(dwr, 1);
			draw(alphapass, allbatches);
		}
	};

	if(glpipeline.alphablend) {
		// Two-Pass OIT
		glEnable(GL_BLEND);
		glBlendFuncSeparate(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA, GL_ONE, GL_ONE_MINUS_SRC_ALPHA);
		glDepthMask(GL_FALSE);
		glEnable(GL_CULL_FACE);
		glCullFace(GL_FRONT);
		dps(false, true); // Pass 1: Inner geometry
		glCullFace(GL_BACK);
		dps(false, true); // Pass 2: Outer geometry
		glDepthMask(GL_TRUE);
		glDisable(GL_BLEND);
		if(!glpipeline.culling)
			glDisable(GL_CULL_FACE);
	}
	else {
		glDisable(GL_BLEND);
		glDepthMask(GL_TRUE);
		if(glpipeline.culling) {
			glEnable(GL_CULL_FACE);
			glCullFace(GL_BACK);
		}
		else
			glDisable(GL_CULL_FACE);
		dps(false, false);

		if(model.HasTransparency()) {
			glEnable(GL_BLEND);
			glBlendFuncSeparate(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA, GL_ONE, GL_ONE_MINUS_SRC_ALPHA);
			glDepthMask(GL_FALSE);
			if(glpipeline.culling) {
				glEnable(GL_CULL_FACE);
				glCullFace(GL_FRONT);
				dps(true, false);
				glCullFace(GL_BACK);
				dps(true, false);
			}
			else {
				glDisable(GL_CULL_FACE);
				dps(true, false);
			}
			glDepthMask(GL_TRUE);
			glDisable(GL_BLEND);
		}
	}

	// Restore safe default polygon mode state
	glPolygonMode(GL_FRONT_AND_BACK, GL_FILL);

	glBindVertexArray(0);
	glUseProgram(0);
}

}