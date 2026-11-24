#include <SculptorCtrl/SculptorCtrl.h>

using namespace Upp;

CONSOLE_APP_MAIN
{
	ModelGL model;
	model.AddBox(Box3D(Point3D(-1, -1, -1), Point3D(1, 1, 1)),
				 model.AddTexture(StreamRaster::LoadFileAny(GetDataFile("Upp.png"))));

	SculptorCtrl sc;
	sc.WhenRender = [&](GLScene& gls) {
		Sizef size = gls.GetSize();
		gls.ClearBuffer(RGBAZero());
		gls.Perspective(M_PI / 3.0f, size.cx / size.cy, 0.1, 100.0);
		gls.LookAt(Point3D(0, 0, 5), Point3D(0, 0, 0), Point3D(0, 1, 0));
		gls.AddLight(Point3D(-1, -1, 1), White());
		gls.AddLight(Point3D(1, 1, 1), Blue());
		gls.Rotate(M_PI_4, M_PI_4, M_PI_4); // 45 degrees per axis
		gls.Render(model);
	};

	PNGEncoder().SaveFile(GetHomeDirFile("uppbox-snapshot-gl.png"), sc.RenderToImage(600, 600));
}