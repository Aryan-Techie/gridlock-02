#version 310 es
// The last step, straight into the window: stretched, one read of the small table that holds contrast, colour and gamma, darker corners, fade. All text follows in the same pass. With EXT_texture_sRGB_decode the root falls away.
precision mediump float; precision mediump sampler2DArray; precision mediump sampler2DArrayShadow; precision mediump sampler2D; precision mediump sampler3D; precision mediump samplerCube;
in vec2 vQ; in highp vec2 vU; uniform sampler2D uPic; uniform sampler3D uTable; uniform vec2 uFade; layout(location=0) out vec4 o;
void main(){ vec3 k=texture(uTable,sqrt(texture(uPic,vU).rgb)*.96875+.015625).rgb; o=vec4(k*(uFade.x-uFade.y*dot(vQ,vQ)),1.); }
