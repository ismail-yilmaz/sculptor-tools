topic "SculptorCtrl";
[i448;a25;kKO9;2 $$1,0#37138531426314131252341829483380:class]
[l288;2 $$2,2#27521748481378242620020725143825:desc]
[0 $$3,0#96390100711032703541132217272105:end]
[H6;0 $$4,0#05600065144404261032431302351956:begin]
[i448;a25;kKO9;2 $$5,0#37138531426314131252341829483370:item]
[l288;a4;*@5;1 $$6,6#70004532496200323422659154056402:requirement]
[l288;i1121;b17;O9;~~~.1408;2 $$7,0#10431211400427159095818037425705:param]
[i448;b42;O9;2 $$8,8#61672508125594000341940100500538:tparam]
[b42;2 $$9,9#13035079074754324216151401829390:normal]
[2 $$0,0#00000000000000000000000000000000:Default]
[{_} 
[ {{10000@(113.42.0) [s0;%% [*@7;4 SculptorCtrl]]}}&]
[s3; &]
[s1;:Upp`:`:SculptorCtrl: [@(0.0.255)3 class][3  ][*3 SculptorCtrl][3  ][@(0.0.255)3 :][3  
][@(0.0.255)3 public][3  Ctrl]&]
[s2; This class provides a hardware`-accelerated 3D rendering component 
for U`+`+ applications, supporting both interactive OpenGL viewports 
and headless offscreen rendering. As the GPU`-backed counterpart 
to the Sculptor software rasterizer, it manages the underlying 
OpenGL context and framebuffers through a unified API that operates 
inside standard desktop UI controls as well as windowless console 
applications. This provides the necessary infrastructure to construct 
3D scenes, manage custom GLSL shaders, apply instance`-bound 
post`-processing effects, and render high`-DPI multisampled images 
directly to memory.&]
[s3; &]
[ {{10000F(128)G(128)@1 [s0;%% [* Constructor detail]]}}&]
[s3; &]
[s5;:Upp`:`:SculptorCtrl`:`:SculptorCtrl`(`): [* SculptorCtrl]()&]
[s2;%% Default constructor. Initializes a new SculptorCtrl with default 
OpenGL context settings.&]
[s3; &]
[s4; &]
[s5;:Upp`:`:SculptorCtrl`:`:SculptorCtrl`(int`,int`,bool`,int`): [* SculptorCtrl]([@(0.0.255) i
nt] [*@3 depthbits], [@(0.0.255) int] [*@3 stencilbits] [@(0.0.255) `=] 
[@3 8], [@(0.0.255) bool] [*@3 doublebuffer] [@(0.0.255) `=] [@(0.0.255) true], 
[@(0.0.255) int] [*@3 samples] [@(0.0.255) `=] [@3 0])&]
[s2;%% Constructor overload. Initializes a new SculptorCtrl instance 
and requests specific framebuffer attributes, including depth 
buffer bits, stencil bits, double buffering, and MSAA samples.&]
[s3;%% &]
[ {{10000F(128)G(128)@1 [s0;%% [* Public Method List]]}}&]
[s3; &]
[s5;:Upp`:`:SculptorCtrl`:`:SetDepthBits`(int`): [@(0.0.255) static] 
[@(0.0.255) void] [* SetDepthBits]([@(0.0.255) int] [*@3 bits])&]
[s2;%% Sets the global default depth buffer bit depth for future 
contexts. Default value is 24.&]
[s3; &]
[s4; &]
[s5;:Upp`:`:SculptorCtrl`:`:SetStencilBits`(int`): [@(0.0.255) static] 
[@(0.0.255) void] [* SetStencilBits]([@(0.0.255) int] [*@3 bits])&]
[s2;%% Sets the global default stencil buffer bit depth for future 
contexts. Default value is 8.&]
[s3; &]
[s4; &]
[s5;:Upp`:`:SculptorCtrl`:`:SetDoubleBuffering`(bool`): [@(0.0.255) static] 
[@(0.0.255) void] [* SetDoubleBuffering]([@(0.0.255) bool] [*@3 enable] 
[@(0.0.255) `=] [@(0.0.255) true])&]
[s2;%% Enables or disables double buffering globally for future contexts. 
Enabled by default.&]
[s3; &]
[s4; &]
[s5;:Upp`:`:SculptorCtrl`:`:SetMSAA`(int`): [@(0.0.255) static] [@(0.0.255) void] 
[* SetMSAA]([@(0.0.255) int] [*@3 samples] [@(0.0.255) `=] [@3 1])&]
[s2;%% Configures the global default number of multisampling (MSAA) 
samples for anti`-aliasing. Default value is 1.&]
[s3; &]
[s4; &]
[s5;:Upp`:`:SculptorCtrl`:`:SetDefaultShaderCache`(const String`&`): [@(0.0.255) static
] [@(0.0.255) void] [* SetDefaultShaderCache]([@(0.0.255) const] String[@(0.0.255) `&] 
[*@3 dir])&]
[s2;%% Sets the default directory directory used to store cached 
OpenGL shader program binaries across all SculptorCtrl instances. 
Passing a valid directory path enables the default shader cache; 
passing an empty string disables it.&]
[s3; &]
[s4; &]
[s5;:Upp`:`:SculptorCtrl`:`:GetDefaultShaderCache`(`): [@(0.0.255) static] 
String [* GetDefaultShaderCache]()&]
[s2;%% Returns the configured default shader cache directory, or 
an empty String if none has been explicitly set.&]
[s3; &]
[s4; &]
[s5;:Upp`:`:SculptorCtrl`:`:EnableDefaultShaderCache`(bool`): [@(0.0.255) static] 
[@(0.0.255) void] [* EnableDefaultShaderCache]([@(0.0.255) bool] [*@3 b] 
[@(0.0.255) `=] [@(0.0.255) true])&]
[s2;%% Enables or disables persistent disk caching of compiled shader 
binaries by default across all SculptorCtrl instances. When enabled 
without an explicit directory, [C@5 tmp/SculptorCtrlShaderCache] 
directory is used.&]
[s3; &]
[s4; &]
[s5;:Upp`:`:SculptorCtrl`:`:DisableDefaultShaderCache`(`): [@(0.0.255) static] 
[@(0.0.255) void] [* DisableDefaultShaderCache]()&]
[s2;%% Disables persistent disk caching of compiled shader binaries 
by default across all SculptorCtrl instances.&]
[s3; &]
[s4; &]
[s5;:Upp`:`:SculptorCtrl`:`:IsDefaultShaderCacheEnabled`(`): [@(0.0.255) static] 
[@(0.0.255) bool] [* IsDefaultShaderCacheEnabled]()&]
[s2;%% Returns true if default shader binary caching is enabled.&]
[s3; &]
[s4; &]
[s5;:Upp`:`:SculptorCtrl`:`:ClearDefaultShaderCache`(`): [@(0.0.255) static] 
[@(0.0.255) void] [* ClearDefaultShaderCache]()&]
[s2;%% Removes all cached shader binary files ([C@5 `*.bin]) from the 
default shader cache directory.&]
[s3; &]
[s4; &]
[s5;:Upp`:`:SculptorCtrl`:`:SetShaderCache`(const String`&`): SculptorCtrl[@(0.0.255) `&
] [* SetShaderCache]([@(0.0.255) const] String[@(0.0.255) `&] [*@3 dir])&]
[s2;%% Sets an instance`-specific shader cache directory for this 
control. Enables caching for this control when [%-*@3 dir ]is non`-empty, 
or disables it when [%-*@3 dir ]is empty. Returns `*this for method 
chaining.&]
[s3;*@3 &]
[s4; &]
[s5;:Upp`:`:SculptorCtrl`:`:SetShaderCache`(bool`): SculptorCtrl[@(0.0.255) `&] 
[* SetShaderCache]([@(0.0.255) bool] [*@3 b] [@(0.0.255) `=] [@(0.0.255) true])&]
[s2;%% Enables or disables shader binary caching for this control, 
overriding the global default setting. Returns `*this. for method 
chaining.&]
[s3; &]
[s4; &]
[s5;:Upp`:`:SculptorCtrl`:`:GetShaderCache`(`)const: String [* GetShaderCache]() 
[@(0.0.255) const]&]
[s2;%% Returns the active shader cache directory for this control 
(the instance`-specific directory if set, otherwise the default 
shader cache directory).&]
[s3; &]
[s4; &]
[s5;:Upp`:`:SculptorCtrl`:`:IsShaderCacheEnabled`(`)const: [@(0.0.255) bool] 
[* IsShaderCacheEnabled]() [@(0.0.255) const]&]
[s2;%% Returns true if shader binary caching is enabled for this 
control, resolving the instance override if set or falling back 
to [C^topic`:`/`/SculptorCtrl`/src`/Upp`_SculptorCtrl`_en`-us`#Upp`:`:SculptorCtrl`:`:IsDefaultShaderCacheEnabled`(`)^ I
sDefaultShaderCacheEnabled][^topic`:`/`/SculptorCtrl`/src`/Upp`_SculptorCtrl`_en`-us`#Upp`:`:SculptorCtrl`:`:IsDefaultShaderCacheEnabled`(`)^ (
)] .&]
[s3; &]
[s4; &]
[s5;:Upp`:`:SculptorCtrl`:`:ClearShaderCache`(`)const: [@(0.0.255) void] 
[* ClearShaderCache]() [@(0.0.255) const]&]
[s2;%% Removes all cached shader binary files ([C@5 `*.bin]) from this 
control`'s active shader cache directory.&]
[s3; &]
[s4; &]
[s5;:Upp`:`:SculptorCtrl`:`:SetShader`(const String`&`,const String`&`,const String`&`): [@(0.0.255) v
oid] [* SetShader]([@(0.0.255) const] String[@(0.0.255) `&] [*@3 name], 
[@(0.0.255) const] String[@(0.0.255) `&] [*@3 vertshader], [@(0.0.255) const] 
String[@(0.0.255) `&] [*@3 fragshader])&]
[s2;%% Clears the shared static shader registry entirely and registers 
this single vertex and fragment shader pair as the sole available 
custom shader. The [%-*@3 name ]acts as a unique identifier for 
binding during the render loop. [/ Note: Calling this method flushes 
any previously added shaders across all instances.]&]
[s3; &]
[s4; &]
[s5;:Upp`:`:SculptorCtrl`:`:SetShader`(const String`&`,const String`&`,const String`&`,bool`): [@(0.0.255) v
oid] [* SetShader]([@(0.0.255) const] String[@(0.0.255) `&] [*@3 name], 
[@(0.0.255) const] String[@(0.0.255) `&] [*@3 vshader], [@(0.0.255) const] 
String[@(0.0.255) `&] [*@3 fshader], [@(0.0.255) bool] [*@3 cache])&]
[s2;%% Clears the shared static shader registry entirely and registers 
this single vertex and fragment shader pair as the sole available 
custom shader. The [%-*@3 name ]acts as a unique identifier for 
binding during the render loop. [%-*@3 cache] flag enables or disables 
disk binary caching for this shader regardless of the control 
or default cache setting.&]
[s3; &]
[s4; &]
[s5;:Upp`:`:SculptorCtrl`:`:AddShader`(const String`&`,const String`&`,const String`&`): [@(0.0.255) v
oid] [* AddShader]([@(0.0.255) const] String[@(0.0.255) `&] [*@3 name], 
[@(0.0.255) const] String[@(0.0.255) `&] [*@3 vertshader], [@(0.0.255) const] 
String[@(0.0.255) `&] [*@3 fragshader])&]
[s2;%% Appends a new vertex and fragment shader program pair to the 
shared static registry. The shader is only added if the specified 
[%-*@3 name] does not already exist, preserving all previously 
registered shaders.&]
[s3; &]
[s4; &]
[s5;:Upp`:`:SculptorCtrl`:`:AddShader`(const String`&`,const String`&`,const String`&`,bool`): [@(0.0.255) v
oid] [* AddShader]([@(0.0.255) const] String[@(0.0.255) `&] [*@3 name], 
[@(0.0.255) const] String[@(0.0.255) `&] [*@3 vshader], [@(0.0.255) const] 
String[@(0.0.255) `&] [*@3 fshader], [@(0.0.255) bool] [*@3 cache])&]
[s2;%% Appends a new vertex and fragment shader program pair to the 
shared static registry. The shader is only added if the specified 
[%-*@3 name] does not already exist, preserving all previously 
registered shaders. [%-*@3 cache] flag enables or disables disk 
binary caching for this shader regardless of the control or default 
cache setting.&]
[s3; &]
[s4; &]
[s5;:Upp`:`:SculptorCtrl`:`:RemoveShader`(const String`&`): [@(0.0.255) void] 
[* RemoveShader]([@(0.0.255) const] String[@(0.0.255) `&] [*@3 name])&]
[s2;%% Removes a specific shader program with [%-*@3 name] and frees 
its GPU resources. Note: Although this is an instance method, 
shaders are stored in a shared static registry.  [/ Note: Calling 
this method removes the shader for all SculptorCtrl instances.]&]
[s3; &]
[s4; &]
[s5;:Upp`:`:SculptorCtrl`:`:ClearShaders`(`): [@(0.0.255) void] [* ClearShaders]()&]
[s2;%% Removes all registered shaders and frees their GPU resources. 
[/ Note: Calling this method removes all of the shaders for all 
SculptorCtrl instances.]&]
[s3; &]
[s4; &]
[s5;:Upp`:`:SculptorCtrl`:`:SetPostProcess`(const String`&`): [@(0.0.255) void] 
[* SetPostProcess]([@(0.0.255) const] String[@(0.0.255) `&] [*@3 fragshader])&]
[s2;%% Enables a custom screen`-space GLSL fragment shader for post`-processing 
on this specific ctrl instance. When defined, this SculptorCtrl 
instance alters its rendering pipeline: It renders the entire 
3D scene into an off`-screen Framebuffer Object (FBO), and then 
draws a a quad using the provided fragment shader. This is ideal 
for instance`-specific full`-screen effects like CRT distortion, 
bloom, vignette, or color grading.&]
[s3; &]
[s4; &]
[s5;:Upp`:`:SculptorCtrl`:`:SetPostProcess`(const String`&`,bool`): [@(0.0.255) void] 
[* SetPostProcess]([@(0.0.255) const] String[@(0.0.255) `&] [*@3 fshader], 
[@(0.0.255) bool] [*@3 cache])&]
[s2;%% Enables a custom screen`-space GLSL fragment shader for post`-processing 
on this specific ctrl instance. When defined, this SculptorCtrl 
instance alters its rendering pipeline: It renders the entire 
3D scene into an off`-screen Framebuffer Object (FBO), and then 
draws a a quad using the provided fragment shader. This is ideal 
for instance`-specific full`-screen effects like CRT distortion, 
bloom, vignette, or color grading. [%-*@3 cache] flag enables or 
disables disk binary caching for this shader.&]
[s3; &]
[s4; &]
[s5;:Upp`:`:SculptorCtrl`:`:ClearPostProcess`(`): [@(0.0.255) void] 
[* ClearPostProcess]()&]
[s2;%% Disables and clears the active post`-processing shader for 
this specific control instance, returning its pipeline to standard 
forward rendering.&]
[s3; &]
[s4; &]
[s5;:Upp`:`:SculptorCtrl`:`:RemoveTexture`(int64`): [@(0.0.255) void] 
[* RemoveTexture](int64 [*@3 tid])&]
[s2;%% Removes a specific OpenGL texture associated with the given 
texture ID [%-*@3 tid] from GPU memory.  [/ Note:] [/ Calling this method 
completely deletes the shared static texture for all instances.]&]
[s3; &]
[s4; &]
[s5;:Upp`:`:SculptorCtrl`:`:ClearTextures`(`): [@(0.0.255) void] [* ClearTextures]()&]
[s2;%% Flushes all cached textures from GPU memory. [/ Note: Calling 
this method completely clears the shared static texture cache 
for all instances.]&]
[s3; &]
[s4; &]
[s5;:Upp`:`:SculptorCtrl`:`:InitScene`(`): [@(0.0.255) virtual void] 
[* InitScene]()&]
[s2;%% Virtual method called once to initialize scene resources like 
registering shaders or loading textures. By default, it invokes 
the [^topic`:`/`/SculptorCtrl`/src`/Upp`_SculptorCtrl`_en`-us`#Upp`:`:SculptorCtrl`:`:WhenInitScene^ W
henInitScene] event.&]
[s3; &]
[s4; &]
[s5;:Upp`:`:SculptorCtrl`:`:InitScene`(Event`): SculptorCtrl[@(0.0.255) `&] 
[* InitScene](Event<> [*@3 cb])&]
[s2; Assigns [C^topic`:`/`/SculptorCtrl`/src`/Upp`_SculptorCtrl`_en`-us`#Upp`:`:SculptorCtrl`:`:WhenInitScene^ W
henInitScene ][C `= ][*@3 cb], marks the pipeline uninitialized so 
the callback runs with an active OpenGL context before the next 
render pass, and returns [C `*this] for method chaining.&]
[s3; &]
[s4; &]
[s5;:Upp`:`:SculptorCtrl`:`:WhenInitScene: Event<> [* WhenInitScene]&]
[s2;%% Triggered during the ctrl`'s initialization phase. Bind this 
event to load models, generate textures, or compile shaders as 
an alternative to overriding [^topic`:`/`/SculptorCtrl`/src`/Upp`_SculptorCtrl`_en`-us`#Upp`:`:SculptorCtrl`:`:InitScene`(`)^ I
nitScene()].&]
[s3; &]
[s4; &]
[s5;:Upp`:`:SculptorCtrl`:`:ClearScene`(`): [@(0.0.255) void] [* ClearScene]()&]
[s2;%% Clears all internal pipeline states and buffered rendering 
data.&]
[s3; &]
[s4; &]
[s5;:Upp`:`:SculptorCtrl`:`:Render`(GLScene`&`): [@(0.0.255) virtual 
void] [* Render](GLScene[@(0.0.255) `&] [*@3 scene])&]
[s2;%% The primary virtual rendering hook. Called every frame to 
populate the GLScene object with rendering commands. By default, 
it invokes the [^topic`:`/`/SculptorCtrl`/src`/Upp`_SculptorCtrl`_en`-us`#Upp`:`:SculptorCtrl`:`:WhenRender^ W
henRender] event.&]
[s3; &]
[s4; &]
[s5;:Upp`:`:SculptorCtrl`:`:Render`(Event`): SculptorCtrl[@(0.0.255) `&] 
[* Render](Event<GLScene[@(0.0.255) `&]> [*@3 cb])&]
[s2;%% Assigns [^topic`:`/`/SculptorCtrl`/src`/Upp`_SculptorCtrl`_en`-us`#Upp`:`:SculptorCtrl`:`:WhenRender^ W
henRender] `= [%-*@3 cb ]and returns `*this for method chaining.&]
[s3; &]
[s4; &]
[s5;:Upp`:`:SculptorCtrl`:`:WhenRender: Event<GLScene[@(0.0.255) `&]> 
[* WhenRender]&]
[s2;%% Triggered every frame. Bind this event to issue rendering 
commands to the GLScene as an alternative to overriding [^topic`:`/`/SculptorCtrl`/src`/Upp`_SculptorCtrl`_en`-us`#Upp`:`:SculptorCtrl`:`:Render`(GLScene`&`)^ R
ender()].&]
[s3; &]
[s4; &]
[s5;:Upp`:`:SculptorCtrl`:`:GetRenderSize`(`)const: Size [* GetRenderSize]() 
[@(0.0.255) const]&]
[s2;%% Returns the active [/ offscreen ]render target size if set, 
or the ctrl`'s current widget size otherwise.&]
[s3; &]
[s4; &]
[s5;:Upp`:`:SculptorCtrl`:`:SizeFromDPI`(double`,double`,int`): [@(0.0.255) static] 
Size [* SizeFromDPI]([@(0.0.255) double] [*@3 widthmm], [@(0.0.255) double] 
[*@3 heightmm], [@(0.0.255) int] [*@3 dpi] [@(0.0.255) `=] [@3 300])&]
[s2; Converts physical dimensions [*@3 widthmm ]and [*@3 heightmm ](in 
millimeters) into pixel dimensions at [*@3 dpi] ([C@5 fround(mm `* 
dpi / 25.4)]), clamped to at least [C@5 1 x 1].&]
[s3; &]
[s4; &]
[s5;:Upp`:`:SculptorCtrl`:`:RenderToImage`(Size`,bool`,int`,int`): Image 
[* RenderToImage](Size [*@3 sz], [@(0.0.255) bool] [*@3 transparent] 
[@(0.0.255) `=] [@(0.0.255) false], [@(0.0.255) int] [*@3 msaa] [@(0.0.255) `=] 
[@3 4], [@(0.0.255) int] [*@3 supersample] [@(0.0.255) `=] [@3 1])&]
[s5;:Upp`:`:SculptorCtrl`:`:RenderToImage`(int`,int`,bool`,int`,int`): Image 
[* RenderToImage]([@(0.0.255) int] [*@3 cx], [@(0.0.255) int] [*@3 cy], 
[@(0.0.255) bool] [*@3 transparent] [@(0.0.255) `=] [@(0.0.255) false], 
[@(0.0.255) int] [*@3 msaa] [@(0.0.255) `=] [@3 4], [@(0.0.255) int] [*@3 supersample] 
[@(0.0.255) `=] [@3 1])&]
[s2; Renders the scene [/ offscreen ]into an [C Image] of dimensions 
[*@3 sz ](or [*@3 cx][%%  ]by [*@3 cy]) without requiring the control 
to be realized in a window. Invokes [C^topic`:`/`/SculptorCtrl`/src`/Upp`_SculptorCtrl`_en`-us`#Upp`:`:SculptorCtrl`:`:InitScene`(`)^ I
nitScene()] automatically prior to the first render if the pipeline 
has not yet been initialized. [*@3 msaa][%%  ]sets the hardware multisample 
count for the offscreen renderbuffer, clamped to ([C@5 1, GL`_MAX`_SAMPLES]) 
 [*@3 supersample][%%  ]sets the supersampling factor, clamped to 
([C@5 1, 4][C )]; the scene is rendered at [*@3 sz][C  `* ][*@3 supersample] 
(clamped to the GPU`'s maximum renderbuffer and texture dimensions) 
and downsampled to [/ sz] via [C Rescale]. If [*@3 transparent][%%  ]is 
[C true], framebuffer alpha is preserved as premultiplied [C@5 IMAGE`_ALPHA]; 
otherwise alpha is forced to [C 255] and the returned image kind 
is [C@5 IMAGE`_OPAQUE]. Returns an empty [C Image] if [*@3 sz ]is non`-positive 
or framebuffer allocation fails.&]
[s3; &]
[s4; &]
[s5;:Upp`:`:SculptorCtrl`:`:RenderToPrintImage`(double`,double`,int`,bool`,int`,int`): I
mage [* RenderToPrintImage]([@(0.0.255) double] [*@3 widthmm], [@(0.0.255) double] 
[*@3 heightmm], [@(0.0.255) int] [*@3 dpi] [@(0.0.255) `=] [@3 300], [@(0.0.255) bool] 
[*@3 transparent] [@(0.0.255) `=] [@(0.0.255) true], [@(0.0.255) int] 
[*@3 msaa] [@(0.0.255) `=] [@3 8], [@(0.0.255) int] [*@3 supersample] [@(0.0.255) `=] 
[@3 2])&]
[s2; Converts physical dimensions [*@3 widthmm][%%  ]and [*@3 heightmm][%%  
](in millimeters) to pixel dimensions at [*@3 dpi][%%  ]via [C^topic`:`/`/SculptorCtrl`/src`/Upp`_SculptorCtrl`_en`-us`#Upp`:`:SculptorCtrl`:`:SizeFromDPI`(double`,double`,int`)^ S
izeFromDPI()] and renders the scene offscreen using [C^topic`:`/`/SculptorCtrl`/src`/Upp`_SculptorCtrl`_en`-us`#Upp`:`:SculptorCtrl`:`:RenderToImage`(Size`,bool`,int`,int`)^ R
enderToImage()] with [*@3 transparent], [*@3 msaa], and [*@3 supersample].&]
[s3; &]
[s0;%% ]]