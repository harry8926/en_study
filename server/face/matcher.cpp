// YuNet detection and five-point alignment, then SFace cosine similarity.
// Status 0 = success, 1 = mismatch, 2 = invalid image/face count, 3 = engine unavailable.
#ifdef _WIN32
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>
#ifdef __MINGW32__
#define _stdcall __stdcall
#ifndef _Frees_ptr_opt_
#define _Frees_ptr_opt_
#endif
#endif
#endif
#include "../../client/include/v100_sal.h"
#include "../../client/include/onnxruntime_c_api.h"
#define STB_IMAGE_IMPLEMENTATION
#define STBI_ONLY_JPEG
#define STBI_NO_STDIO
#define STBI_MAX_DIMENSIONS 1024
#include "stb_image.h"
#include <vector>
#include <string>
#include <iostream>
#include <algorithm>
#include <cmath>
#include <stdexcept>
#include <cstring>

namespace {
using namespace std;
struct BadImage {};
struct Image {
    int w,h;
    unsigned char* pixels;
    Image(const string& data) {
        const string prefix="data:image/jpeg;base64,";
        if(data.size()>60000 || data.find(prefix)!=0) throw BadImage();
        vector<unsigned char> bytes;
        unsigned bits=0, count=0;
        const char* alphabet="ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789+/";
        for(size_t i=prefix.size(); i<data.size() && data[i]!='='; ++i) {
            const char *p=strchr(alphabet,data[i]);
            if(!p || !data[i]) throw BadImage();
            bits=(bits<<6)|(p-alphabet); count+=6;
            if(count>=8) {count-=8; bytes.push_back((unsigned char)(bits>>count));}
        }
        int channels;
        if(bytes.size()<100) throw BadImage();
        pixels=stbi_load_from_memory(&bytes[0],int(bytes.size()),&w,&h,&channels,3);
        if(!pixels) throw BadImage();
        if(w!=h || w<96 || w>512) {stbi_image_free(pixels); throw BadImage();}
    }
    ~Image(){stbi_image_free(pixels);}
    float sample(double x,double y,int c) const {
        if(x<0 || y<0 || x>=w || y>=h) return 0;
        int i=int(x),j=int(y),nx=min(i+1,w-1),ny=min(j+1,h-1);
        double a=x-i,b=y-j;
        return float((1-b)*((1-a)*pixels[3*(j*w+i)+c]+a*pixels[3*(j*w+nx)+c])+
                     b*((1-a)*pixels[3*(ny*w+i)+c]+a*pixels[3*(ny*w+nx)+c]));
    }
};
struct Engine {
    const OrtApi *api;
    OrtEnv *env;
    OrtMemoryInfo *mem;
    OrtSessionOptions *opts;
    OrtSession *detector,*recognizer;
    Engine():api(NULL),env(NULL),mem(NULL),opts(NULL),detector(NULL),recognizer(NULL){}
    ~Engine(){
        if(detector) api->ReleaseSession(detector);
        if(recognizer) api->ReleaseSession(recognizer);
        if(opts) api->ReleaseSessionOptions(opts);
        if(mem) api->ReleaseMemoryInfo(mem);
        if(env) api->ReleaseEnv(env);
    }
    void check(OrtStatus *status) {
        if(status) {
            api->ReleaseStatus(status);
            throw runtime_error("Face model failed");
        }
    }
    void init(){
#ifdef _WIN32
        static HMODULE dll=LoadLibraryW(L"onnxruntime.dll");
        if(!dll) throw runtime_error("Runtime unavailable");
        decltype(&OrtGetApiBase) get=reinterpret_cast<decltype(&OrtGetApiBase)>(GetProcAddress(dll,"OrtGetApiBase"));
        if(!get) throw runtime_error("Runtime incompatible");
        api=get()->GetApi(ORT_API_VERSION);
#else
        api=OrtGetApiBase()->GetApi(ORT_API_VERSION);
#endif
        if(!api) throw runtime_error("Runtime incompatible");
        check(api->CreateEnv(ORT_LOGGING_LEVEL_ERROR,"face",&env));
        check(api->CreateCpuMemoryInfo(OrtArenaAllocator,OrtMemTypeDefault,&mem));
        check(api->CreateSessionOptions(&opts));
        check(api->SetIntraOpNumThreads(opts,2));
        check(api->SetInterOpNumThreads(opts,1));
#if defined(FACE_CLI)
#define FACE_FOLDER ""
#elif defined(_WIN32)
#define FACE_FOLDER "face/"
#else
#define FACE_FOLDER "../face/"
#endif
        check(api->CreateSession(env,ORT_TSTR_ON_MACRO(FACE_FOLDER) ORT_TSTR("face_detection_yunet_2023mar.onnx"),opts,&detector));
        check(api->CreateSession(env,ORT_TSTR_ON_MACRO(FACE_FOLDER) ORT_TSTR("face_recognition_sface_2021dec.onnx"),opts,&recognizer));
    }
    struct Tensors {
        const OrtApi* api;
        OrtValue *input,*values[12];
        Tensors(const OrtApi* a):api(a),input(NULL){memset(values,0,sizeof values);}
        ~Tensors(){
            if(input) api->ReleaseValue(input);
            for(int i=0;i<12;++i) if(values[i]) api->ReleaseValue(values[i]);
        }
    };
    void infer(OrtSession *model,vector<float>& data,int size,const char *name,
               const char **outputs,int count,Tensors& t,float** result) {
        int64_t shape[]={1,3,size,size};
        check(api->CreateTensorWithDataAsOrtValue(mem,&data[0],data.size()*sizeof(float),shape,4,
             ONNX_TENSOR_ELEMENT_DATA_TYPE_FLOAT,&t.input));
        check(api->Run(model,NULL,&name,&t.input,1,outputs,count,t.values));
        for(int i=0;i<count;++i) {
            OrtTensorTypeAndShapeInfo *info=NULL;
            check(api->GetTensorTypeAndShape(t.values[i],&info));
            size_t length=0;
            OrtStatus *status=api->GetTensorShapeElementCount(info,&length);
            api->ReleaseTensorTypeAndShapeInfo(info);
            check(status);
            int side=80>>(i%3);
            if(length!=size_t(count==1?128:side*side*(i<6?1:i<9?4:10))) throw runtime_error("Model shape");
            check(api->GetTensorMutableData(t.values[i],(void**)&result[i]));
        }
    }
    struct Face {double x,y,w,h,score,points[10];};
    Face detect(const Image& image) {
        vector<float> data(3*640*640);
        double scale=image.w/640.;
        for(int y=0;y<640;++y) for(int x=0;x<640;++x) for(int c=0;c<3;++c)
            data[(c*640+y)*640+x]=image.sample(scale*x,scale*y,2-c);
        Tensors t(api);
        float* v[12];
        const char* out[]={"cls_8","cls_16","cls_32","obj_8","obj_16","obj_32",
                           "bbox_8","bbox_16","bbox_32","kps_8","kps_16","kps_32"};
        infer(detector,data,640,"input",out,12,t,v);
        vector<Face> found;
        Face best={};
        for(int k=0;k<3;++k) {
            int stride=8<<k,side=640/stride;
            for(int i=0;i<side*side;++i) {
                double confidence=sqrt(double(v[k][i])*v[k+3][i]);
                if(!(confidence>=0.80)) continue;
                float *box=v[k+6]+4*i;
                Face f;
                f.score=confidence;
                f.w=stride*exp(double(box[2])); f.h=stride*exp(double(box[3]));
                f.x=stride*(i%side+box[0])-f.w/2; f.y=stride*(i/side+box[1])-f.h/2;
                for(int p=0;p<10;++p) f.points[p]=stride*((p%2?i/side:i%side)+v[k+9][i*10+p]);
                found.push_back(f);
                if(confidence>best.score) best=f;
            }
        }
        if(best.w<110 || best.h<110) throw BadImage();
        for(size_t i=0;i<found.size();++i) {
            const Face& f=found[i];
            double w=min(f.x+f.w,best.x+best.w)-max(f.x,best.x);
            double h=min(f.y+f.h,best.y+best.h)-max(f.y,best.y);
            if(w<=0 || h<=0 || w*h<0.25*(f.w*f.h+best.w*best.h-w*h)) throw BadImage();
        }
        return best;
    }
    vector<float> embed(const Image& image) {
        Face f=detect(image);
        // Fit a similarity transform from the 112 px SFace template to the source.
        const double ref[]={38.2946,51.6963,73.5318,51.5014,56.0252,71.7366,41.5493,92.3655,70.7299,92.2041};
        double x=0,y=0,u=0,v=0,a=0,b=0,d=0;
        for(int i=0;i<10;i+=2) {
            x+=ref[i]/5; y+=ref[i+1]/5; u+=f.points[i]/5; v+=f.points[i+1]/5;
        }
        for(int i=0;i<10;i+=2) {
            double dx=ref[i]-x,dy=ref[i+1]-y,du=f.points[i]-u,dv=f.points[i+1]-v;
            a+=dx*du+dy*dv; b+=dx*dv-dy*du; d+=dx*dx+dy*dy;
        }
        a/=d;b/=d;
        vector<float> data(3*112*112);
        for(int j=0;j<112;++j) for(int i=0;i<112;++i) {
            double sx=(u+a*(i-x)-b*(j-y))*image.w/640, sy=(v+b*(i-x)+a*(j-y))*image.h/640;
            for(int c=0;c<3;++c) data[(c*112+j)*112+i]=image.sample(sx,sy,c);
        }
        Tensors t(api);
        float* out;
        const char *name="fc1";
        infer(recognizer,data,112,"data",&name,1,t,&out);
        return vector<float>(out,out+128);
    }
};
}
int matchFaces(const std::string& reference,const std::string& probe) {
    try {
        Image enrolled(reference);
        Engine engine;
        engine.init();
        vector<float> a=engine.embed(enrolled);
        if(probe.empty()) return 0; // Enrollment validation only.
        vector<float> b=engine.embed(Image(probe));
        double ab=0,aa=0,bb=0;
        for(size_t i=0;i<a.size();++i) {aa+=a[i]*a[i];bb+=b[i]*b[i];ab+=a[i]*b[i];}
        return aa>0 && bb>0 && ab/sqrt(aa*bb)>=0.50 ? 0 : 1;
    } catch(const BadImage&) {return 2;} catch(...) {return 3;}
}
#ifdef FACE_CLI
int main() {
    std::string reference,probe;
    if(!std::getline(std::cin,reference) || !std::getline(std::cin,probe)) return 3;
    return matchFaces(reference,probe);
}
#endif
