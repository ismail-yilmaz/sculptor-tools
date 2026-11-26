struct GLPipeline : Moveable<GLPipeline> {
    struct LightSource : Moveable<LightSource> {
        Point3D dir;
        RGBA    color;
    };
    
    struct OverlayItem : Moveable<OverlayItem> {
        Image img;
        Point pos;
        float z;
    };

    struct ContextObjects : Moveable<ContextObjects> {
        GLuint fboid = 0;
        GLuint msaafbo = 0;
        GLuint postfbo = 0;
        GLuint quadvao = 0;
        GLuint overlayvao = 0;
        bool   fbodirty = false;
        bool   msaadirty = false;
        bool   postdirty = false;
    };

    struct ProgUniforms : Moveable<ProgUniforms> {
        GLint                    umodelview = -1;
        GLint                    uprojection = -1;
        GLint                    unormalmatrix = -1;
        GLint                    ulightcount = -1;
        GLint                    uusetex = -1;
        GLint                    udrawwire = -1;
        GLint                    utex = -1;
        GLint                    ulightdir[32];
        GLint                    ulightcol[32];
        VectorMap<String, GLint> custom;

        ProgUniforms();
    };

    Vector<LightSource>                    lights;
    Vector<OverlayItem>                    overlays;
    static VectorMap<int64, GLuint>        texturecache;
                               
    MatrixGL                               projection;
    MatrixGL                               modelview;
    Vector<MatrixGL>                       modelviewstack;
                               
    static GLuint                          defprogram;
    static VectorMap<String, GLuint>       userprograms;
    static GLuint                          postprogram;
    static GLuint                          overlayprog;
    static GLuint                          overlayvbo;
    static VectorMap<GLuint, ProgUniforms> progcache;
    static bool                            defaultshadercache;
    static String                          defaultshadercachedir;

    int                                    shadercache;
    String                                 shadercachedir;
    GLuint                                 curprogram;
    Size                                   viewsize;
    VectorMap<int64, ContextObjects>       ctxobjects;
    GLuint                                 fbotex;
    GLuint                                 fbodepth;
    Size                                   fbosize;
    GLuint                                 msaacolor;
    GLuint                                 msaadepth;
    Size                                   msaasize;
    int                                    fbosamples;
    GLuint                                 posttex;
    GLuint                                 postdepth;
    Size                                   postsize;
    GLuint                                 quadvbo;
                                      
    VectorMap<String, float>               floats;
    VectorMap<String, Point3D>             vec3s;
    VectorMap<String, RGBA>                rgbas;
                                      
    bool                                   culling:1;
    bool                                   wireframe:1;
    bool                                   shading:1;
    bool                                   alphablend:1;
    bool                                   bilinear:1;
    bool                                   mipmap:1;
                                      
    void                                   Init();
    void                                   Begin(Size viewsize);
    void                                   End(Size viewsize);
    Size                                   BeginOffscreen(Size viewsize, int msaa);
    Image                                  EndOffscreen(bool transparent);
    void                                   Clear();
    void                                   Reset();
    bool                                   HasGLResources() const;
    void                                   DestroyContextGL(int64 ctx);
    void                                   DestroyGL();
    bool                                   IsShaderCacheEnabled() const;
    static void                            ClearDefaultShaderCache();
    void                                   ClearShaderCache() const;
    static const ProgUniforms&             GetProgUniforms(GLuint prog);
    static GLint                           GetCustomUniform(GLuint prog, const String& name);
    static void                            InvalidateProgram(GLuint prog);
    GLuint                                 CompileProg(const String& vsh, const String& fsh);
    GLuint                                 CompileProg(const String& vsh, const String& fsh, bool cache);

    GLPipeline();
    ~GLPipeline();
};