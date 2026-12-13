#include <windows.h>
#include <d3dcompiler.h>
#include <wrl/client.h>
#include <cstdio>
#include <fstream>
#include <sstream>
using Microsoft::WRL::ComPtr;
std::string read(const char* name){
    std::ifstream f(name);
    std::ostringstream s;s<<f.rdbuf();return s.str();
}
int main(){
    auto source=read("src/scene.hlsl")+"\n"+read("src/finish.hlsl");
    auto env=read("src/atmosphere.hlsl");
    std::ostringstream out;
    bool failed=false;
    for(const char* entry:{"surfaceVS","shadowVS","craftVS","full","surfacePS","skyPS","bloomPS","finishPS","environment"}){
        auto& code=!strcmp(entry,"environment")?env:source;
        auto profile=strstr(entry,"VS")||!strcmp(entry,"full")?"vs_5_0":"ps_5_0";
        ComPtr<ID3DBlob> blob,err;
        auto result=D3DCompile(code.data(),code.size(),entry,nullptr,nullptr,entry,profile,D3DCOMPILE_OPTIMIZATION_LEVEL3,0,&blob,&err);
        if(err)printf("%s\n",static_cast<const char*>(err->GetBufferPointer()));
        if(FAILED(result)){failed=true;continue;}
        auto ptr=(unsigned char*)blob->GetBufferPointer();
        out<<"static const unsigned char "<<entry<<"Code[]={";
        for(unsigned i=0;i<blob->GetBufferSize();i++)out<<(i%32==0?"\n":"")<<unsigned(ptr[i])<<',';
        out<<"};\n";
        printf("%s  %zu bytes\n",entry,blob->GetBufferSize());
    }
    if(failed)return 1;
    std::ofstream("build/effects.hpp")<<out.str();
}
