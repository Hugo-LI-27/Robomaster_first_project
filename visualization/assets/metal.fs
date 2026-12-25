#version 330
in vec3 pos;
in vec3 normal;
in vec2 flags;
in vec4 albedo;
in vec2 shadowUV;
uniform int lightPass;
uniform sampler2D texture0;
uniform vec3 cameraPos;
uniform vec3 bots[6];
uniform vec4 blocks[9];
uniform vec4 ranges;
uniform vec4 selected;
uniform vec2 state;
out vec4 finalColor;

// 抗锯齿细线，随着相机距离逐渐淡出。
float stripe(float d, float w, float pixel) {
    return 1.-smoothstep(w, w+pixel, abs(d));
}
vec3 deck(vec3 color) {
    vec2 p=vec2(pos.x,-pos.z);
    float px=max(.001,length(fwidth(p))*.55);
    if(flags.y<1.5) {
        vec2 seam=abs(fract(p+.5)-.5);
        float joint=min(seam.x,seam.y);
        float fine=min(abs(seam.x-.5),abs(seam.y-.5));
        color *= .978+.022*cos(3.14159*(floor(p.x)+floor(p.y)));
        color -= vec3(.108)*stripe(joint,.003,px);
        color += vec3(.075)*stripe(joint-.014,.001,px);
        color += vec3(.046)*stripe(fine,.001,px);
        color += vec3(.23)*stripe(joint,.005,px)*stripe(max(seam.x,seam.y),.052,px);
        for(int j=0;j<9;j++){
            vec4 b=blocks[j];
            vec2 q=abs(p-b.xy)-b.zw;
            float ao=length(max(q,vec2(0)));
            color *= 1.-(j<4?.54:.20)*exp(-ao*10.);
        }
        float edge=min(min(p.x,12.-p.x),min(p.y,8.-p.y));
        color *= .68+.32*smoothstep(.0,.26,edge);
        float side=min(p.x,12.-p.x);
        vec3 tint=p.x<6.?vec3(.135,.50,1.):vec3(1.,.18,.13);
        color += tint*(.14*exp(-side*1.6)+.14*exp(-3.*abs(side-1.)-2.*abs(p.y-4.)));
    }
    for (int i=0;i<6;i++){
        vec2 q=(p-bots[i].xy)/bots[i].z;
        color *= 1.-.63*exp(-1.5*dot(q,q));
    }
    if(ranges.z>0.){
        vec2 v=p-ranges.xy;
        float dist=length(v);
        float phi=atan(v.y,v.x);
        float move=dist-ranges.z;
        float fire=dist-ranges.w;
        vec3 cold=vec3(.23,.86,.91);
        vec3 warm=vec3(1.,.69,.29);
        color=mix(color,cold,step(move,0.)*(.065+.09*exp(min(move,0.)*6.)));
        color=mix(color,cold,stripe(move,.009,px)*.93);
        color=mix(color,warm,stripe(fire,.01,px)*step(.35,fract(phi*20.37))*.91);
    }
    if(selected.z>0.) {
        vec2 d=p-selected.xy;
        float radius=length(d)-selected.z;
        float dash=step(.20,fract(atan(d.y,d.x)*.63662+.1));
        vec3 accent=selected.w>.5?vec3(1.,.34,.23):vec3(.20,.76,1.);
        color+=accent*(.5*exp(-abs(radius)*18.)+.87*stripe(radius,.018,px)*dash);
    }
    return color;
}
// 直接在障碍物原有六个面着色，所有图案都在尺寸边界内。
vec3 barrier(vec3 n) {
    vec4 wall=blocks[clamp(int(flags.y+.5)-3,0,3)];
    vec2 uv=(vec2(pos.x,-pos.z)-wall.xy)/wall.zw;
    vec3 shell=albedo.rgb, amber=vec3(.91,.64,.28);
    if(n.y>.9) {
        float band=fract((uv.x-.36*uv.y)*1.62+.25);
        float edge=max(abs(uv.x),abs(uv.y));
        return mix(shell,amber,(1.-smoothstep(.82,.89,edge))*smoothstep(.44,.55,band));
    }
    float u=abs(abs(n.x)>.5?uv.y:uv.x);
    float z=pos.y/flags.x;
    if(u>.84 || abs(z-.5)>.39) return shell;
    if(abs(z-.76)<.052) return amber;
    if(u<.54 && z>.23 && z<.61 && fract(z*10.)<.36) return shell*.52;
    return vec3(.25,.31,.36);
}
void main() {
    // 高度编码为两通道，保留毫米级精度。0 是未投影的 HUD 头像，1 写入，2 采样。
    vec3 sun=normalize(vec3(-6.,13.,-5.));
    float height=.5+dot(sun,pos)/32.;
    if(lightPass==1) {
        finalColor=vec4(floor(height*255.)/255.,fract(height*255.),0.,1.);
        return;
    }
    vec3 n=normalize(normal);
    vec3 v=normalize(cameraPos-pos);
    vec3 l=normalize(vec3(-.52,.9,.46));
    vec3 b=normalize(vec3(.38,.45,-.68));
    float diffuse=.44+.48*max(0.,dot(n,l))+.24*max(0.,dot(n,b))+.085*n.y;
    float spec=pow(max(0.,dot(n,normalize(v+l))),42.);
    float rim=pow(1.-clamp(dot(v,n),0.,1.),3.);
    float blocked=0.;
    if(lightPass==2) {
        float bias=mix(.001,.00042,max(0.,dot(n,sun)));
        for(int k=-1;k<=1;++k) for(int j=-1;j<=1;++j) {
            vec2 h=texture(texture0,shadowUV+vec2(j,k)/2048.).rg;
            blocked+=step(height+bias,h.x+h.y/255.)/9.;
        }
    }
    float shine=pow(max(0.,dot(n,normalize(v+sun))),24.);
    vec3 color=albedo.rgb*diffuse+vec3(.84,.92,1.)*(spec*.30+rim*.16+shine*.17);
    if(flags.y>2.5) {
        color=barrier(n)*diffuse+vec3(.065*spec);
    } else if(flags.y>.5) {
        vec3 plate=albedo.rgb*(diffuse*.87)+vec3(.025)*spec+vec3(.07)*shine;
        color=deck(plate);
    }
    color*=1.-blocked*.38;
    // 细微喷砂颗粒，抑制大块纯色，不影响战术标线。
    float grain=fract(52.982*fract(dot(gl_FragCoord.xy,vec2(.06711,.00584))));
    color+=(grain-.5)*.018;
    if(flags.y<.5) color=mix(color,albedo.rgb*1.18,flags.x);
    color=mix(color,vec3(.08+dot(color,vec3(.12,.19,.06))),state.x);
    color=mix(color,vec3(1.,.70,.36),state.y);
    finalColor=vec4(color,albedo.a);
}
