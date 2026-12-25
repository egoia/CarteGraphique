
#version 330

//* blinn phong

//SURFACE TO LIGHT 
float diffuse_light(vec3 normal, vec3 light){
    return max(0.0, dot(normal, light));
}

float specular_light(vec3 normal, vec3 light, vec3 view, float shininess){
    vec3 halfway = normalize(light + view);
    return pow(max(0.0, dot(normal, halfway)), shininess);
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
	vertex_light_dir = light_pos - position;
	vertex_view_dir = cam_position - position;
}
#endif

#ifdef FRAGMENT_SHADER
in vec2 vertex_texcoord;
in vec3 vertex_normal;
in vec3 vertex_light_dir;
in vec3 vertex_view_dir;

uniform sampler2D diffuse_texture;
uniform vec3 diffuse_color;
uniform float diffuse_strength;

uniform vec3 specular_color;  //TODO peut etre texture
uniform float specular_strength;
uniform float specular_shininess;//TODO peut etre texture

out vec4 fragment_color;

void main( )
{
	vec4 diffuse_sample = texture(diffuse_texture, vertex_texcoord);
	if (diffuse_sample.a < 0.5)
		discard;

	vec3 normal = normalize(vertex_normal);
	if (!gl_FrontFacing)
		normal = -normal;
	vec3 light = normalize(vertex_light_dir);
	vec3 view = normalize(vertex_view_dir);

	float diffuse_factor = diffuse_strength * diffuse_light(normal, light);
	vec3 diffuse = diffuse_factor * diffuse_sample.rgb * diffuse_color;

	float specular_factor = specular_strength * specular_light(normal, light, view, specular_shininess);
	vec3 specular = specular_factor * specular_color;

	fragment_color = vec4(clamp(specular + diffuse, 0.0, 1.0), 1.0);
	//fragment_color = vec4(diffuse_sample.rgb * diffuse_color, 1.0);
}

#endif
