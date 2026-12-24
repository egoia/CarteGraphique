
#version 330

//* blinn phong

//SURFACE TO LIGHT 
float diffuse_light(vec3 normal, vec3 light){
    return max(0.0,dot(normal, light));
}

float specular_light(vec3 normal, vec3 light, vec3 view, float shininess){
    vec3 r = light - 2 * dot(light, normal)*normal;
    return pow(max(0.0, dot(-view, r)), shininess);
}

#ifdef VERTEX_SHADER
layout(location= 0) in vec3 position;
uniform mat4 mvpMatrix;

uniform vec3 cam_position;
out vec3 vertex_view_dir;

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
	vertex_view_dir = normalize(position - cam_position);
}
#endif

#ifdef FRAGMENT_SHADER
in vec2 vertex_texcoord;
in vec3 vertex_normal;
in vec3 vertex_light_dir;
in vec3 vertex_view_dir;

uniform sampler2D diffuse_color;
uniform float diffuse_strength;

uniform vec3 specular_color;  //TODO peut etre texture
uniform float specular_strength;
uniform float specular_shininess;//TODO peut etre texture

out vec4 fragment_color;

void main( )
{
	vec4 diffuse_sample = texture(diffuse_color, vertex_texcoord);
	float diffuse_factor = diffuse_strength * diffuse_light(vertex_normal, vertex_light_dir);
	vec3 diffuse = diffuse_factor * diffuse_sample.rgb;

	float specular_factor = specular_strength * specular_light(vertex_normal, vertex_light_dir, vertex_view_dir, specular_shininess);
	vec3 specular = specular_factor * specular_color.rgb;

	fragment_color= vec4(clamp(specular + diffuse, 0.0, 1.0), 1.0);
}

#endif
