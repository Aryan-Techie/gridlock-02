#version 310 es
// The last step, straight into the window: stretched, one read of the small table that holds contrast, colour and gamma, darker corners, fade. All text follows in the same pass. With EXT_texture_sRGB_decode the root falls away.
precision highp float;
uniform highp vec4 uAt; out vec2 vQ; out vec2 vU;
void main(){ vec2 q=vec2(gl_VertexID&1,gl_VertexID>>1)*4.-1.; gl_Position=vec4(q,0.,1.); vQ=q; vU=q*uAt.xy+uAt.zw; }
