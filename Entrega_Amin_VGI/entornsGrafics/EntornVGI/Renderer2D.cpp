#include "pch.h"
#include "Renderer2D.h"
#include <gl/SOIL2.h>
#include <algorithm>
#include <array>
#include <cmath>
#include <iomanip>
#include <sstream>
#include <stdexcept>
namespace galaga {
std::filesystem::path Renderer2D::executableDirectory() {
    wchar_t path[32768]{};GetModuleFileNameW(nullptr,path,32768);
    return std::filesystem::path(path).parent_path();
}
void Renderer2D::initialize() {
    const char* vs=R"(#version 330 core
layout(location=0) in vec2 position;
layout(location=1) in vec2 uv;
layout(location=2) in vec4 color;
out vec2 texCoord;out vec4 tint;
void main(){gl_Position=vec4(position.x/640.0-1.0,1.0-position.y/360.0,0,1);texCoord=uv;tint=color;})";
    const char* fs=R"(#version 330 core
in vec2 texCoord;in vec4 tint;out vec4 outColor;uniform sampler2D image;
void main(){outColor=texture(image,texCoord)*tint;})";
    auto compile=[](GLenum type,const char* source) {
        GLuint sh=glCreateShader(type);glShaderSource(sh,1,&source,nullptr);glCompileShader(sh);
        GLint ok=0;glGetShaderiv(sh,GL_COMPILE_STATUS,&ok);
        if(!ok){char log[2048]{};glGetShaderInfoLog(sh,2048,nullptr,log);glDeleteShader(sh);throw std::runtime_error(log);}return sh;
    };
    GLuint v=compile(GL_VERTEX_SHADER,vs),f=compile(GL_FRAGMENT_SHADER,fs);
    program=glCreateProgram();glAttachShader(program,v);glAttachShader(program,f);glLinkProgram(program);
    glDeleteShader(v);glDeleteShader(f);
    GLint ok=0;glGetProgramiv(program,GL_LINK_STATUS,&ok);
    if(!ok)throw std::runtime_error("No se ha podido enlazar el shader HUD.");
    glGenVertexArrays(1,&vao);glGenBuffers(1,&vbo);
    glBindVertexArray(vao);glBindBuffer(GL_ARRAY_BUFFER,vbo);
    glEnableVertexAttribArray(0);glVertexAttribPointer(0,2,GL_FLOAT,GL_FALSE,sizeof(Vertex),nullptr);
    glEnableVertexAttribArray(1);glVertexAttribPointer(1,2,GL_FLOAT,GL_FALSE,sizeof(Vertex),(void*)(2*sizeof(float)));
    glEnableVertexAttribArray(2);glVertexAttribPointer(2,4,GL_FLOAT,GL_FALSE,sizeof(Vertex),(void*)(4*sizeof(float)));
    auto texture=[](GLuint& id,int w,int h,const unsigned char* data){
        glGenTextures(1,&id);glBindTexture(GL_TEXTURE_2D,id);
        glTexImage2D(GL_TEXTURE_2D,0,GL_RGBA8,w,h,0,GL_RGBA,GL_UNSIGNED_BYTE,data);
        glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_MIN_FILTER,GL_NEAREST);glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_MAG_FILTER,GL_NEAREST);
        glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_WRAP_S,GL_CLAMP_TO_EDGE);glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_WRAP_T,GL_CLAMP_TO_EDGE);
    };
    unsigned char pixel[]={255,255,255,255};texture(white,1,1,pixel);
    // Original 5x7 glyph atlas generated once. No installed-font dependency.
    const char* glyphs="ABCDEFGHIJKLMNOPQRSTUVWXYZ0123456789:/.-+[]!<>";
    const unsigned char rows[][7]={
      {14,17,17,31,17,17,17},{30,17,17,30,17,17,30},{15,16,16,16,16,16,15},
      {30,17,17,17,17,17,30},{31,16,16,30,16,16,31},{31,16,16,30,16,16,16},
      {15,16,16,23,17,17,15},{17,17,17,31,17,17,17},{31,4,4,4,4,4,31},
      {7,2,2,2,18,18,12},{17,18,20,24,20,18,17},{16,16,16,16,16,16,31},
      {17,27,21,21,17,17,17},{17,25,25,21,19,19,17},{14,17,17,17,17,17,14},
      {30,17,17,30,16,16,16},{14,17,17,17,21,18,13},{30,17,17,30,20,18,17},
      {15,16,16,14,1,1,30},{31,4,4,4,4,4,4},{17,17,17,17,17,17,14},
      {17,17,17,17,17,10,4},{17,17,17,21,21,21,10},{17,17,10,4,10,17,17},
      {17,17,10,4,4,4,4},{31,1,2,4,8,16,31},
      {14,17,19,21,25,17,14},{4,12,4,4,4,4,14},{14,17,1,2,4,8,31},
      {30,1,1,14,1,1,30},{2,6,10,18,31,2,2},{31,16,16,30,1,1,30},
      {14,16,16,30,17,17,14},{31,1,2,4,8,8,8},{14,17,17,14,17,17,14},{14,17,17,15,1,1,14},
      {0,4,4,0,4,4,0},{1,1,2,4,8,16,16},{0,0,0,0,0,6,6},{0,0,0,31,0,0,0},
      {0,4,4,31,4,4,0},{14,8,8,8,8,8,14},{14,2,2,2,2,2,14},{4,4,4,4,4,0,4},
      {2,4,8,16,8,4,2},{8,4,2,1,2,4,8}};
    std::array<unsigned char,128*64*4> atlas{};
    for(int i=0;glyphs[i];++i){unsigned ch=unsigned(glyphs[i]);int x=(ch%16)*8,y=(ch/16)*8;
        for(int r=0;r<7;++r)for(int c=0;c<5;++c)if(rows[i][r]&(1<<(4-c))){auto p=((y+r)*128+x+c)*4;atlas[p]=atlas[p+1]=atlas[p+2]=atlas[p+3]=255;}}
    texture(font,128,64,atlas.data());glBindVertexArray(0);
}
void Renderer2D::release(){if(scoreLabel)glDeleteTextures(1,&scoreLabel);if(font)glDeleteTextures(1,&font);if(white)glDeleteTextures(1,&white);if(vbo)glDeleteBuffers(1,&vbo);if(vao)glDeleteVertexArrays(1,&vao);if(program)glDeleteProgram(program);scoreLabel=font=white=vbo=vao=program=0;}
void Renderer2D::begin(int width,int height){
    glDisable(GL_SCISSOR_TEST);glDisable(GL_DEPTH_TEST);glDepthMask(GL_TRUE);glDisable(GL_CULL_FACE);glPolygonMode(GL_FRONT_AND_BACK,GL_FILL);
    float s=std::min(width/1280.f,height/720.f);int vw=int(1280*s),vh=int(720*s);glViewport((width-vw)/2,(height-vh)/2,vw,vh);
    glEnable(GL_BLEND);glBlendFunc(GL_SRC_ALPHA,GL_ONE_MINUS_SRC_ALPHA);
    glUseProgram(program);glUniform1i(glGetUniformLocation(program,"image"),0);glActiveTexture(GL_TEXTURE0);
    glBindVertexArray(vao);glBindBuffer(GL_ARRAY_BUFFER,vbo);
}
void Renderer2D::finish(){
    flush();
    // One upload for the complete HUD pass; retain draw ordering for overlays.
    glBufferData(GL_ARRAY_BUFFER,vertices.size()*sizeof(Vertex),vertices.data(),GL_STREAM_DRAW);
    for(const auto& batch:batches){glBindTexture(GL_TEXTURE_2D,batch.texture);glDrawArrays(GL_TRIANGLES,batch.first,batch.count);}
    vertices.clear();batches.clear();pendingStart=0;
    glBindVertexArray(0);glUseProgram(0);glDisable(GL_BLEND);
}
void Renderer2D::flush(unsigned int texture){
    int count=int(vertices.size())-pendingStart;if(count<=0)return;
    batches.push_back({texture?texture:white,pendingStart,count});pendingStart+=count;
}
void Renderer2D::quad(float x,float y,float w,float h,Color c,float u1,float v1,float u2,float v2){
    Vertex a{x,y,u1,v1,c.r,c.g,c.b,c.a},b{x+w,y,u2,v1,c.r,c.g,c.b,c.a},d{x,y+h,u1,v2,c.r,c.g,c.b,c.a},e{x+w,y+h,u2,v2,c.r,c.g,c.b,c.a};vertices.insert(vertices.end(),{a,b,e,a,e,d});
}
void Renderer2D::image(unsigned int texture,float x,float y,float w,float h){
    flush();quad(x,y,w,h,{1,1,1,1});flush(texture);
}
void Renderer2D::border(float x,float y,float w,float h,Color c){quad(x,y,w,2,c);quad(x,y+h-2,w,2,c);quad(x,y,2,h,c);quad(x+w-2,y,2,h,c);}
void Renderer2D::text(const std::string& value,float x,float y,int height,Color c,bool center){
    flush();float unit=height/7.f,advance=unit*6;if(center)x-=(value.size()*advance-unit)*.5f;
    for(unsigned char ch:value){if(ch>='a'&&ch<='z')ch-=32;if(ch>127)ch=' ';float u=float((ch%16)*8)/128,v=float((ch/16)*8)/64;quad(x,y,unit*5,float(height),c,u,v,u+5.f/128,v+7.f/64);x+=advance;}flush(font);
}
void Renderer2D::wrappedText(const std::string& value,float x,float y,float width,int height,Color color,int maxLines){
    const int columns=std::max(1,int(width/(height/7.f*6.f)));
    std::string lineText,word;int count=0;
    auto emit=[&]{if(!lineText.empty()&&count<maxLines){text(lineText,x,y+count*(height+9.f),height,color);++count;lineText.clear();}};
    auto add=[&]{if(word.empty())return;if(!lineText.empty()&&int(lineText.size()+word.size()+1)>columns)emit();if(!lineText.empty())lineText+=' ';lineText+=word;word.clear();};
    for(char ch:value){if(ch==' '||ch=='\n'){add();if(ch=='\n')emit();}else word+=ch;}
    add();emit();
}
void Renderer2D::gradient(float x,float y,float w,float h,Color top,Color bottom){
    Vertex a{x,y,0,0,top.r,top.g,top.b,top.a},b{x+w,y,1,0,top.r,top.g,top.b,top.a};
    Vertex c{x+w,y+h,1,1,bottom.r,bottom.g,bottom.b,bottom.a},d{x,y+h,0,1,bottom.r,bottom.g,bottom.b,bottom.a};
    vertices.insert(vertices.end(),{a,b,c,a,c,d});
}
void Renderer2D::line(float x1,float y1,float x2,float y2,float thickness,Color color){
    const float dx=x2-x1,dy=y2-y1,length=std::sqrt(dx*dx+dy*dy);if(length<.01f)return;
    const float nx=-dy/length*thickness*.5f,ny=dx/length*thickness*.5f;
    Vertex a{x1+nx,y1+ny,0,0,color.r,color.g,color.b,color.a},b{x2+nx,y2+ny,1,0,color.r,color.g,color.b,color.a};
    Vertex c{x2-nx,y2-ny,1,1,color.r,color.g,color.b,color.a},d{x1-nx,y1-ny,0,1,color.r,color.g,color.b,color.a};
    vertices.insert(vertices.end(),{a,b,c,a,c,d});
}
void Renderer2D::glow(float x,float y,float radius,Color color){
    for(int i=0;i<48;++i){const float a=i*6.2831853f/48,b=(i+1)*6.2831853f/48;
        vertices.push_back({x,y,.5f,.5f,color.r,color.g,color.b,color.a});
        vertices.push_back({x+std::cos(a)*radius,y+std::sin(a)*radius,0,0,color.r,color.g,color.b,0});
        vertices.push_back({x+std::cos(b)*radius,y+std::sin(b)*radius,1,1,color.r,color.g,color.b,0});}
}
void Renderer2D::circle(float x,float y,float radius,Color color,float thickness){
    for(int i=0;i<48;++i){const float a=i*6.2831853f/48,b=(i+1)*6.2831853f/48;
        line(x+std::cos(a)*radius,y+std::sin(a)*radius,x+std::cos(b)*radius,y+std::sin(b)*radius,thickness,color);}
}
void Renderer2D::panel(float x,float y,float w,float h,Color accent,bool selected){
    gradient(x,y,w,h,selected?Color{.045f,.095f,.14f,.96f}:Color{.018f,.035f,.065f,.95f},{.009f,.017f,.035f,.96f});
    border(x,y,w,h,selected?accent:Color{.12f,.20f,.29f,.8f});
    quad(x,y,w,selected?3.f:1.f,{accent.r,accent.g,accent.b,selected?.95f:.5f});
    if(selected){line(x,y,x+18,y,3,accent);line(x,y,x,y+18,3,accent);line(x+w,y+h,x+w-18,y+h,3,accent);line(x+w,y+h,x+w,y+h-18,3,accent);}
}
Renderer2D::Color Renderer2D::skinColor(int skin){
    const Color colors[]={{.82f,.9f,1},{.24f,.87f,1},{1,.3f,.55f},{.35f,1,.65f},{.68f,.45f,1},{1,.72f,.2f},{.72f,.94f,1},{.34f,.47f,.7f},{1,.27f,.82f}};
    return colors[std::clamp(skin,0,8)];
}
Renderer2D::Color Renderer2D::moduleColor(ModuleType type){
    switch(type){case ModuleType::Damage:return {1,.57f,.25f};case ModuleType::FireRate:return {1,.79f,.3f};
    case ModuleType::Regen:return {.35f,1,.69f};case ModuleType::Hull:return {.3f,.8f,1};
    case ModuleType::Armour:return {.59f,.67f,1};case ModuleType::Engine:return {.7f,.43f,1};
    case ModuleType::Missile:return {1,.35f,.63f};default:return {.28f,.37f,.47f};}
}
void Renderer2D::equipmentSlots(const Game3D& g,float y,bool choosing){
    const Color whiteC{.91f,.95f,1},muted{.48f,.61f,.72f},cyan{.25f,.87f,1};
    const char* keys[]={"Z","X","C"};
    const float start=choosing?147.f:462.f,width=choosing?310.f:250.f,gap=choosing?28.f:12.f;
    for(int i=0;i<3;++i){const float x=start+i*(width+gap);const auto& slot=g.equipment[i];const Color accent=moduleColor(slot.type);
        panel(x,y,width,choosing?75.f:66.f,accent,choosing&&i==g.activeEquipSlot);
        text(choosing?std::string(keys[i])+"  RANURA "+std::to_string(i+1):"SLOT "+std::to_string(i+1),x+12,y+10,8,choosing&&i==g.activeEquipSlot?cyan:muted);
        std::string name=slot.type==ModuleType::None?"SIN MODULO":Game3D::moduleName(slot.type);
        text(name,x+12,y+29,choosing?13:11,slot.type==ModuleType::None?muted:whiteC);
        if(slot.type!=ModuleType::None){for(int level=0;level<5;++level)quad(x+width-65+level*9,y+14,6,5,level<slot.tier?accent:Color{.10f,.17f,.22f});}
        if(choosing&&i==g.activeEquipSlot)text("REEMPLAZO SELECCIONADO",x+12,y+55,7,cyan);
    }
}
void Renderer2D::background(const Game3D& g,int width,int height){
    begin(width,height);glClearColor(.002f,.005f,.012f,1);glClear(GL_COLOR_BUFFER_BIT|GL_DEPTH_BUFFER_BIT);
    gradient(0,0,1280,720,{.006f,.016f,.039f,1},{.002f,.006f,.017f,1});
    glow(130,150,520,{.04f,.38f,.6f,.13f});glow(1120,470,490,{.35f,.06f,.58f,.14f});
    for(int i=0;i<120;++i){const float x=float((i*277+91)%1278),base=float((i*157+49)%718);
        const float y=std::fmod(base+g.uiTime*(1.5f+(i%4)),720.f),pulse=.28f+.22f*std::sin(g.uiTime*(.4f+i%3)+i);
        quad(x,y,i%11==0?2.f:1.f,i%11==0?2.f:1.f,{.62f,.82f,1,pulse});
        if(i%23==0){line(x-3,y,x+3,y,1,{.4f,.7f,1,pulse*.5f});line(x,y-3,x,y+3,1,{.4f,.7f,1,pulse*.5f});}}
    if(g.phase==Phase::Menu){
        circle(640,360,264,{.15f,.36f,.57f,.12f});
        for(int i=0;i<3;++i){const float x=215+i*300.f;panel(x,257,250,242,skinColor(g.profile.selectedSkins[i]),i==g.selectedShip);}
    }else if(g.phase==Phase::Hangar){
        circle(370,365,183,{.18f,.49f,.68f,.25f});circle(370,365,204,{.18f,.49f,.68f,.09f});
        line(155,510,585,510,1,{.18f,.49f,.68f,.35f});
    }
    finish();
}
void Renderer2D::overlay(const Game3D& g,int width,int height){
    begin(width,height);
    const Color whiteC{.91f,.95f,1},yellow{1,.78f,.28f},red{1,.3f,.35f},cyan{.25f,.87f,1},green{.35f,1,.69f},muted{.48f,.61f,.72f};
    const char* ships[]={"FLECHA","DELTA","DOBLE MOTOR"};
    const bool base=g.phase==Phase::Menu||g.phase==Phase::Hangar||g.phase==Phase::Slots;
    if(base){
        text("VGI / ORBITAL DIVISION",42,28,9,muted);
        text("CREDITOS  "+std::to_string(g.profile.credits),995,28,12,yellow);
        line(42,50,1238,50,1,{.15f,.31f,.43f,.7f});
        text("PERFIL LOCAL",42,686,8,muted);
        text("MEJOR SECTOR  "+std::to_string(g.profile.bestLevel),1000,686,8,cyan);
    }
    if(g.phase==Phase::Menu){
        text("GALAGA 3D",642,82,52,{.04f,.22f,.32f},true);text("GALAGA 3D",640,78,52,whiteC,true);
        text("ROGUE SECTORS",640,153,15,cyan,true);
        text("UNA NAVE. TRES MODULOS. HASTA DONDE PUEDAS LLEGAR.",640,197,11,muted,true);
        for(int i=0;i<3;++i){const float x=340+i*300.f;const bool selected=i==g.selectedShip;
            text("0"+std::to_string(i+1),x-104,274,12,selected?cyan:muted);
            text(ships[i],x,460,17,selected?whiteC:muted,true);
            text(Game3D::skinName(g.profile.selectedSkins[i]),x,486,8,skinColor(g.profile.selectedSkins[i]),true);}
        text("1 / 2 / 3  ELIGE TU NAVE",640,522,11,muted,true);
        panel(415,556,450,52,cyan,true);text("ENTER  INICIAR INCURSION",640,574,19,whiteC,true);
        text("H  HANGAR Y SKINS",410,633,12,cyan,true);text("T  ORBITAL SLOTS",867,633,12,yellow,true);
        text("WASD VOLAR   ESPACIO DISPARAR   Q MISIL   P PAUSA",640,663,9,muted,true);
    }else if(g.phase==Phase::Hangar){
        text("HANGAR",105,85,40,whiteC);text("CONSERVA TU NAVE. CAMBIA SU IDENTIDAD.",107,145,11,muted);
        text(ships[std::clamp(g.selectedShip,0,2)],370,192,22,whiteC,true);
        text(Game3D::skinName(g.currentSkin()),370,541,18,skinColor(g.currentSkin()),true);
        text("1 / 2 / 3  CAMBIAR NAVE",370,580,11,muted,true);
        text("COLECCION DE SKINS",740,192,15,whiteC);
        int unlocked=0;
        for(int skin=0;skin<Game3D::SkinCount;++skin){const float x=740+(skin%3)*145.f,y=228+(skin/3)*83.f;const bool owned=g.skinUnlocked(skin),selected=skin==g.currentSkin();
            if(owned)++unlocked;const Color color=skinColor(skin);panel(x,y,132,69,color,selected);
            if(owned){quad(x+13,y+12,22,12,color);quad(x+39,y+12,8,12,{color.r*.4f,color.g*.4f,color.b*.4f});}
            else{border(x+14,y+12,18,14,{.2f,.27f,.34f});line(x+17,y+10,x+29,y+24,2,{.2f,.27f,.34f});}
            text(Game3D::skinName(skin),x+12,y+41,8,owned?whiteC:muted);
            if(selected)quad(x+118,y+12,5,5,cyan);}
        text(std::to_string(unlocked)+" / "+std::to_string(Game3D::SkinCount)+" DESBLOQUEADAS",740,499,11,cyan);
        text("Q / E  RECORRER SKINS DISPONIBLES",740,534,11,whiteC);
        text("LAS SKINS SOLO CAMBIAN EL ASPECTO",740,565,9,muted);
        panel(740,604,420,44,yellow,true);text("T  GANAR SKINS EN SLOTS",950,619,14,yellow,true);
        text("ENTER  INICIAR INCURSION     ESC  VOLVER",370,633,10,whiteC,true);
    }else if(g.phase==Phase::Slots){
        text("ORBITAL SLOTS",640,92,38,whiteC,true);text("TRES RODILLOS. UN NUEVO ASPECTO PARA TU NAVE.",640,157,11,muted,true);
        text("GIRO  "+std::to_string(Game3D::SlotCost)+" CREDITOS",640,198,14,yellow,true);
        for(int i=0;i<3;++i){const float x=235+i*280.f;panel(x,252,250,222,{.27f,.45f,.66f},false);
            const float stop=.75f+i*.6f;const bool rolling=g.slotSpinning&&g.slotTime<stop;
            const int value=rolling?(g.reels[i]+int(g.uiTime*(18.f+i*3)))%Game3D::SkinCount:g.reels[i];
            const Color color=skinColor(value);const float wiggle=rolling?std::sin(g.uiTime*34.f+i)*6.f:0;
            glow(x+125,347,92,{color.r,color.g,color.b,.17f});circle(x+125,343+wiggle,40,color,2);
            line(x+102,364+wiggle,x+125,317+wiggle,3,color);line(x+125,317+wiggle,x+148,364+wiggle,3,color);line(x+112,347+wiggle,x+138,347+wiggle,2,color);
            text("0"+std::to_string(value+1),x+125,404,13,whiteC,true);
            text(Game3D::skinName(value),x+125,438,11,color,true);
            quad(x+12,274,226,1,{.13f,.24f,.36f,.7f});}
        text(g.slotSpinning?"TRANSMISION EN CURSO":"ENTER / ESPACIO  GIRAR",640,518,21,g.slotSpinning?cyan:yellow,true);
        if(!g.slotSpinning&&!g.statusMessage.empty())wrappedText(g.statusMessage,245,561,790,13,g.slotRewardSkin>=0?green:cyan,2);
        else text("LOS CREDITOS SE CONSIGUEN SUPERANDO SECTORES",640,564,10,muted,true);
        text("GARANTIA DE SKIN EN HASTA 3 GIROS",640,614,10,muted,true);
        text("H  EQUIPAR SKINS     ESC  VOLVER",640,652,11,whiteC,true);
    }else if(g.phase==Phase::Upgrade){
        quad(0,0,1280,720,{.002f,.009f,.023f,.91f});
        text("SECTOR "+std::to_string(g.level)+" COMPLETADO",640,46,13,cyan,true);
        text("ELIGE UNA MEJORA",640,85,32,whiteC,true);
        text("+"+std::to_string(g.lastRewardCredits)+" CREDITOS  /  TU EQUIPO DEFINE LA SIGUIENTE RONDA",640,141,10,yellow,true);
        bool empty=false;for(const auto& slot:g.equipment)empty|=slot.type==ModuleType::None;
        for(int i=0;i<3;++i){const float x=147+i*338.f;const auto type=g.offers[i];const Color accent=moduleColor(type);
            panel(x,190,310,300,accent,false);glow(x+155,249,72,{accent.r,accent.g,accent.b,.13f});
            circle(x+155,247,25,accent,2);text(std::to_string(i+1),x+155,238,19,whiteC,true);
            text(Game3D::moduleName(type),x+155,294,18,whiteC,true);
            wrappedText(Game3D::moduleDescription(type),x+23,339,264,12,muted,4);
            const int power=g.modulePower(type);
            std::string effect=power>0?"POTENCIAR MODULO":empty?"EQUIPAR MODULO":"REEMPLAZA RANURA "+std::to_string(g.activeEquipSlot+1);
            text(effect,x+155,460,9,accent,true);}
        text("TRES RANURAS DE EQUIPO",126,517,10,whiteC);
        text("Z / X / C  ELIGE QUE RANURA REEMPLAZAR",802,517,8,muted);
        equipmentSlots(g,546,true);
        text("LAS MEJORAS DURAN ESTA INCURSION. TUS SKINS Y CREDITOS SE CONSERVAN.",640,662,9,muted,true);
        text("1 / 2 / 3 ELEGIR    ENTER PRIMERA    ESPACIO CONSERVAR EQUIPO",640,689,10,cyan,true);
    }else{
        // The central playfield stays free; telemetry remains at the edges.
        gradient(0,0,1280,83,{.007f,.015f,.03f,.97f},{.007f,.015f,.03f,.76f});
        quad(28,80,1224,1,{.2f,.51f,.65f,.35f});
        text("PUNTOS",30,18,10,muted);text(std::to_string(g.score),30,40,24,whiteC);
        if(g.multiplier>1)text("X"+std::to_string(g.multiplier),210,47,13,yellow);
        const std::string stage=g.stage==Stage::Combat?"FORMACION HOSTIL":g.stage==Stage::Evasion?"CORREDOR DE ASTEROIDES":"ACORAZADO";
        text(g.rogueMode?"SECTOR "+std::to_string(g.level):"OLEADA "+std::to_string(g.wave),640,17,18,whiteC,true);
        text(stage,640,49,10,cyan,true);
        const char* weapons[]={"SIMPLE","DOBLE","TRIPLE","MISIL"};
        text("CREDITOS  "+std::to_string(g.profile.credits),1000,19,11,yellow);
        text(g.stage==Stage::Evasion?"ESQUIVA / CABINA":"ARMA  "+std::string(weapons[std::clamp(int(g.weapon),0,3)]),1000,48,11,whiteC);
        if(g.stage==Stage::Boss){quad(420,92,440,6,{.19f,.065f,.10f});quad(420,92,440.f*std::max(0,g.bossHealth)/std::max(1,g.bossMaxHealth),6,red);}
        if(g.stage==Stage::Evasion)text("RESISTE  "+std::to_string(std::max(0,int(std::ceil(g.stageDuration-g.stageTime))))+" S",640,109,13,yellow,true);
        else if(g.stage==Stage::Combat)text("HOSTILES  "+std::to_string(g.remaining()),640,107,10,muted,true);
        if(g.rogueMode){
            const bool regen=g.health<g.maxHealth&&g.health>0&&g.regenDelay<=0&&g.phase==Phase::Playing;
            const float ratio=std::clamp(g.health/std::max(1.f,g.maxHealth),0.f,1.f);
            const Color hp=ratio<.3f?red:regen?green:cyan;
            panel(28,623,404,77,hp,false);
            text("VIDA",42,633,10,muted);text(std::to_string(int(std::ceil(g.health)))+" / "+std::to_string(int(g.maxHealth)),292,632,14,whiteC);
            quad(42,658,376,12,{.065f,.12f,.18f});quad(42,658,376*ratio,12,hp);
            for(int tick=1;tick<10;++tick)quad(42+37.6f*tick,658,1,12,{.006f,.018f,.025f,.5f});
            std::string label="CASCO ESTABLE";
            if(g.health<=0)label="CASCO DESTRUIDO";
            else if(g.phase==Phase::Paused&&g.health<g.maxHealth)label="REGENERACION EN PAUSA";
            else if(regen){std::ostringstream rate;rate<<std::fixed<<std::setprecision(1)<<g.regenRate;label="REGENERANDO  +"+rate.str()+" VIDA/S";}
            else if(g.health<g.maxHealth)label="REGENERACION EN  "+std::to_string(int(std::ceil(g.regenDelay)))+" S";
            text(label,42,681,8,regen?green:muted);
            equipmentSlots(g,634,false);
        }else{
            text("VIDAS  "+std::to_string(g.lives),30,662,13,cyan);
            text("CAMPANA CLASICA",1020,662,10,muted);
        }
        text("WASD VOLAR   ESPACIO DISPARAR   1-4 ARMAS   P PAUSA",30,601,8,muted);
        const std::string special=g.specialCooldown<=0?"Q  MISIL LISTO":"Q  RECARGA "+std::to_string(int(std::ceil(g.specialCooldown)))+" S";
        text(g.stage==Stage::Evasion?"ARMAS EN ESPERA":special,1028,601,9,g.stage!=Stage::Evasion&&g.specialCooldown<=0?yellow:muted);
        if(g.stageTime<1.6f&&g.phase==Phase::Playing&&g.stage!=Stage::Evasion)
            text(g.stage==Stage::Boss?"SENAL DE GRAN AMENAZA":"CONTACTOS EN APROXIMACION",640,147,13,yellow,true);
        if(g.damageFlash>0&&g.phase==Phase::Playing){const Color damage{1,.17f,.24f,.75f*std::min(1.f,g.damageFlash/.35f)};
            quad(0,83,1280,5,damage);quad(0,714,1280,6,damage);quad(0,88,5,626,damage);quad(1275,88,5,626,damage);}
        if(g.phase==Phase::Paused||g.phase==Phase::Victory||g.phase==Phase::Defeat){
            quad(0,83,1280,637,{.001f,.004f,.012f,.78f});panel(280,170,720,380,g.phase==Phase::Defeat?red:cyan,true);
            text(g.phase==Phase::Paused?"EN PAUSA":g.phase==Phase::Victory?"SECTOR LIBERADO":"INCURSION TERMINADA",640,208,28,g.phase==Phase::Defeat?red:whiteC,true);
            if(g.phase==Phase::Paused){
                text("WASD / FLECHAS  VOLAR",640,274,14,whiteC,true);
                text(g.stage==Stage::Evasion?"BUSCA LOS HUECOS. LAS ARMAS ESTAN EN ESPERA.":"ESPACIO DISPARAR   1-4 ARMAS   Q MISIL",640,314,11,muted,true);
                text("P  REANUDAR",640,383,20,cyan,true);
                text("ESC  ABANDONAR Y VOLVER AL MENU",640,450,12,whiteC,true);
                text("SE REINICIA EL EQUIPO. CONSERVAS TUS SKINS Y CREDITOS.",640,497,9,muted,true);
            }else{
                text("SECTOR "+std::to_string(g.level)+"    PUNTOS "+std::to_string(g.score),640,282,17,whiteC,true);
                text("BAJAS "+std::to_string(g.kills)+"    TIEMPO "+std::to_string(int(g.time))+" S",640,323,12,muted,true);
                text("CREDITOS EN EL HANGAR  "+std::to_string(g.profile.credits),640,365,12,yellow,true);
                text("R  NUEVA INCURSION",640,430,19,cyan,true);text("ESC  VOLVER A LA BASE",640,495,11,whiteC,true);
            }
        }
    }
    finish();
}
}
