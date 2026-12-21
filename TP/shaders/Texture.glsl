
#version 330

#ifdef VERTEX_SHADER
layout(location= 0) in vec3 position;
uniform mat4 mvpMatrix;

layout(location= 1) in vec3 normal;
out vec3 vertex_normal;

uniform vec3 light_pos = vec3(0,0,0);
out vec3 vertex_light_dir;

layout(location= 2) in vec2 texcoord;
out vec2 vertex_texcoord;

void main( )
{
    gl_Position= mvpMatrix * vec4(position, 1);
	vertex_normal = normal;
	vertex_texcoord = texcoord;
	vertex_light_dir = normalize(light_pos - position);
}
#endif

#ifdef FRAGMENT_SHADER
in vec2 vertex_texcoord;
in vec3 vertex_normal;
in vec3 vertex_light_dir;

uniform sampler2D diffuse_color;

out vec4 fragment_color;

void main( )
{
	vec4 sample = texture(diffuse_color, vertex_texcoord);
	
	float cos_theta= max(0, dot(vertex_normal, vertex_light_dir));
	fragment_color= vec4(sample.rgb * cos_theta, sample.a);
}

#endif
