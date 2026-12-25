
//! \file tp.cpp code de depart minimaliste


#include "wavefront.h"
#include "texture.h"

#include "draw.h"        
#include "app_camera.h"        // classe Application a deriver


//TODO fonction qui retourne l'indice 1D des cases visibles

//TODO fonction teste visibilité 



// utilitaire. creation d'une grille / repere. permet de visualiser l'espace autour des objets.
Mesh make_grid( const int n= 10 )
{
    Mesh grid= Mesh(GL_LINES);
    
    // grille
    grid.color(White());
    float w= float(n-1) / 2;
    for(int x= 0; x < n; x++)
    {
        grid.vertex(x -w, 0, -w); 
        grid.vertex(x -w, 0,  w);
    }
    for(int z= 0; z < n; z++)
    {
        grid.vertex(-w, 0, z -w); 
        grid.vertex( w, 0, z -w); 
    }
    
    // axes XYZ
    grid.color(Red());
    grid.vertex(Point(0, .1, 0));
    grid.vertex(Point(1, .1, 0));
    
    grid.color(Green());
    grid.vertex(Point(0, .1, 0));
    grid.vertex(Point(0, 1, 0));
    
    grid.color(Blue());
    grid.vertex(Point(0, .1, 0));
    grid.vertex(Point(0, .1, 1));
    
    glLineWidth(2);
    
    return grid;
}


class TP : public AppCamera
{
public:
    // constructeur : donner les dimensions de l'image, et eventuellement la version d'openGL.
    TP( ) : AppCamera(1024, 640) {}

    //fonction qui donne un indice 1D d'une case à partir d'un point
    int GridIndex(Vector p){

        const Vector floating_grid_pos = (p-GRID_MIN)/CELL_SIZE;
        const Vector grid_pos(floor(floating_grid_pos.x),floor(floating_grid_pos.y),floor(floating_grid_pos.z));

        return GRID_SIZE.y * GRID_SIZE.x * grid_pos.z + GRID_SIZE.x * grid_pos.y + grid_pos.x; 
    }

    // fonction qui donne le material index a partir du group index
    int MaterialIndex(int group_index){
        const int cell_count = GRID_SIZE.x * GRID_SIZE.y * GRID_SIZE.z;
        //TODO verifier
        return group_index / cell_count;
    }

    //fonction qui donne le grid index à partir du group index
    int GridIndex(int group_index){
        const int cell_count = GRID_SIZE.x * GRID_SIZE.y * GRID_SIZE.z;
        return group_index % cell_count;
    }
    
    // creation des objets de l'application
    int init( )
    {
        camera().lookat(Point(0, 0, 0), 30.0f);

        m_objet= read_mesh("data/san-miguel.obj");

        //*TRIE PAR MATIERE PUIS PAR CASE
        Point pmin, pmax;
        m_objet.bounds(pmin, pmax);
        GRID_MIN = (Vector)pmin;
        const Vector grid_size_float = (pmax - pmin)/CELL_SIZE;
        GRID_SIZE = Vector(ceil(grid_size_float.x), ceil(grid_size_float.y),ceil(grid_size_float.z));
        const int cell_count = GRID_SIZE.x * GRID_SIZE.y * GRID_SIZE.z;

        std::vector<unsigned int> triangle_order;

        for(int i = 0; i<m_objet.triangle_count(); i++){
            const TriangleData t = m_objet.triangle(i);
            const Vector center = ((Vector)t.a + (Vector)t.c + (Vector)t.b)/3;
            const unsigned int grid_index = GridIndex(center);

            const unsigned int material_index = m_objet.triangle_material_index(i);

            
            const unsigned int group_index = material_index * cell_count + grid_index;
            triangle_order.push_back(group_index);
        }


        groups = m_objet.groups(triangle_order);

        vao = 0;

        vboUV = 0;
        vboPos = 0;
        vboNormals = 0;
        ebo = 0;

        glGenVertexArrays(1, &vao);
        glGenBuffers(1, &vboPos);
        glGenBuffers(1, &vboUV);
        glGenBuffers(1, &vboNormals);

        glBindVertexArray(vao);
        //*POSITIONS
        glBindBuffer(GL_ARRAY_BUFFER, vboPos);

        glBufferData(GL_ARRAY_BUFFER, m_objet.vertex_buffer_size(), m_objet.positions().data(), GL_STATIC_DRAW); 

        glEnableVertexAttribArray(0);
        glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, 0, nullptr);

        //*INDICES
        if (m_objet.index_count() > 0){
            glGenBuffers(1, &ebo);
            glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, ebo);

            glBufferData(GL_ELEMENT_ARRAY_BUFFER, m_objet.index_count() * sizeof(unsigned int), m_objet.indices().data(), GL_STATIC_DRAW); 
        }
            

        //*NORMALS
        glBindBuffer(GL_ARRAY_BUFFER, vboNormals);

        glBufferData(GL_ARRAY_BUFFER, m_objet.normal_buffer_size(), m_objet.normals().data(), GL_STATIC_DRAW); 

        glEnableVertexAttribArray(1);
        glVertexAttribPointer(1, 3, GL_FLOAT, GL_FALSE, 0, nullptr);

        //*TEXTCOORD
        glBindBuffer(GL_ARRAY_BUFFER, vboUV);

        glBufferData(GL_ARRAY_BUFFER, m_objet.texcoord_buffer_size(), m_objet.texcoords().data(), GL_STATIC_DRAW); 

        glEnableVertexAttribArray(2);
        glVertexAttribPointer(2, 2, GL_FLOAT, GL_FALSE, 0, nullptr);

        //*TEXTURE 
        textures.resize(m_objet.materials().texture_filenames.size());
        for(int i =0; i<m_objet.materials().texture_filenames.size(); i++){
            glGenTextures(1, &textures[i]);
            glBindTexture(GL_TEXTURE_2D, textures[i]);
            
            //Wraping parameters
            glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_REPEAT);	
            glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_REPEAT);

            //Filtering parameters
            glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
            glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);

            std::string filename = m_objet.materials().texture_filenames[i];
            std::cout  << "handling : " << filename << std::endl;
            ImageData image= read_image_data(filename.c_str());

            //TODO REVOIR CE GROS CODE
            if (image.width == 0 || image.height == 0 ||
                (image.channels != 3 && image.channels != 4)) {
                std::cerr << "Invalid texture image: " << filename
                          << " (channels: " << image.channels << ")\n";
                return -1;
            }

            const GLenum format = image.channels == 4 ? GL_RGBA : GL_RGB;
            const GLint internalFormat = image.channels == 4 ? GL_RGBA8 : GL_RGB8;
            GLint previousUnpackAlignment;
            glGetIntegerv(GL_UNPACK_ALIGNMENT, &previousUnpackAlignment);
            glPixelStorei(GL_UNPACK_ALIGNMENT, 1);
            glTexImage2D(GL_TEXTURE_2D, 0, internalFormat, image.width, image.height, 0,
                         format, GL_UNSIGNED_BYTE, image.data());
            glPixelStorei(GL_UNPACK_ALIGNMENT, previousUnpackAlignment);
            //TODO FIN GROS CODE
            glGenerateMipmap(GL_TEXTURE_2D);
            glBindTexture(GL_TEXTURE_2D, 0);
        }
        //*WHITE TEXTURE
        GLuint white = 0;
        glGenTextures(1, &white);
        glBindTexture(GL_TEXTURE_2D, white);
        
        //Wraping parameters
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_REPEAT);	
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_REPEAT);

        //Filtering parameters
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);

        const unsigned char whitePixel[] = {255, 255, 255, 255};

        glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA, 1, 1, 0, GL_RGBA, GL_UNSIGNED_BYTE, whitePixel);
        glGenerateMipmap(GL_TEXTURE_2D);
        glBindTexture(GL_TEXTURE_2D, 0);

        textures.push_back(white);

        //*SHADER
        shader = read_program("shaders/blinn_phong.glsl");
        if(!program_ready(shader))
        {
            program_print_errors(shader, "shaders/blinn_phong.glsl");
            return -1;
        }
     
        
        // etat openGL par defaut
        glClearColor(0.f, 0.f, 0.f, 1.f);        // couleur par defaut de la fenetre
        
        glClearDepth(1.f);                          // profondeur par defaut
        glDepthFunc(GL_LESS);                       // ztest, conserver l'intersection la plus proche de la camera
        glEnable(GL_DEPTH_TEST);                    // activer le ztest
        glDisable(GL_BLEND);

        return 0;   // pas d'erreur, sinon renvoyer -1
    }
    
    // destruction des objets de l'application
    int quit( )
    {
        m_objet.release();
        release_program(shader);
        release_buffers(vao);
        for(int i = 0; i<textures.size();i++){
            glDeleteTextures(1, &textures[i]);
        }
        return 0;   // pas d'erreur
    }
    
    // dessiner une nouvelle image
    int render( )
    {
        // transformations standards
        Transform model= Identity();
        float near = 0.01f;
        float far  = 1000.0f;

        Transform view = camera().view();
        Transform projection = Perspective(
            45.0f,
            float(window_width()) / float(window_height()),
            near,
            far
        );
        
        // Transform viewport= Viewport(window_width(), window_height());
        glViewport(0, 0, window_width(), window_height());
        
        // couleur et profondeur par defaut
        glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);
        
        
        // dessine un objet... avec sa propre transformation model
        glUseProgram(shader);            
        
        //MVP
        Transform mvp = projection * view * model;
        int mvpLocation = glGetUniformLocation(shader, "mvpMatrix");
        glUniformMatrix4fv(
            mvpLocation,
            1,
            GL_TRUE,
            mvp.data()
        );

        //cam position
        int cam_position_location = glGetUniformLocation(shader, "cam_position");
        glUniform3f(cam_position_location, camera().position().x, camera().position().y, camera().position().z);

        //light
        int light_pos_location = glGetUniformLocation(shader, "light_pos");
        glUniform3f(light_pos_location, 128.0f, 200.0f, 128.0f);

        //diffuse strength
        int diffuse_strength_location = glGetUniformLocation(shader, "diffuse_strength");
        glUniform1f(diffuse_strength_location, .6f);

        //specular color
        int specular_color_location = glGetUniformLocation(shader, "specular_color");
        glUniform3f(specular_color_location, 1.0f, 1.0f, 1.0f);

        //specular strength
        int specular_strength_location = glGetUniformLocation(shader, "specular_strength");
        glUniform1f(specular_strength_location, .2f);

        //specular strength
        int specular_shininess_location = glGetUniformLocation(shader, "specular_shininess");
        glUniform1f(specular_shininess_location, 32.f);

        int material_count = m_objet.materials().count();
        int current_group_index = 0;

        for(int i =0; i<material_count; i++){
            
            //diffuse texture
            glActiveTexture(GL_TEXTURE0);
            int texture_index = m_objet.materials().materials[i].diffuse_texture;
            if (texture_index == -1) texture_index = textures.size() - 1; 

            glBindTexture(GL_TEXTURE_2D, textures[texture_index]); 
            int textLocation = glGetUniformLocation(shader, "diffuse_texture");
            glUniform1i(textLocation, 0);

            int color_location = glGetUniformLocation(shader, "diffuse_color");
            Color color = m_objet.materials().materials[i].diffuse;
            glUniform3f(color_location, color.r, color.g, color.b);

            //! Comme j'ai choisi de faire l'affichage matiere par matiere je dois faire le test de visibilité autant de fois qu'il y a de matiere par case dans le pire des cas ou sinon je dois me débrouiller avec un gros vecteur 
            while(current_group_index < groups.size() && MaterialIndex(groups[current_group_index].index) == i){
                glBindVertexArray(vao);
                if (m_objet.index_count() > 0) {
                    glDrawElements(
                        GL_TRIANGLES,
                        groups[current_group_index].n,
                        GL_UNSIGNED_INT,
                        (void*)(groups[current_group_index].first * sizeof(unsigned int))
                    );
                } else {
                    glDrawArrays(GL_TRIANGLES, groups[current_group_index].first, groups[current_group_index].n);
                }

                current_group_index++;
            }
        }
        
        return 1;
    }

protected:
    Mesh m_objet;
    std::vector<TriangleGroup> groups;
    GLuint vao, ebo, vboPos, vboUV, vboNormals, shader;
    std::vector<GLuint> textures;

    const float CELL_SIZE = 1;
    Vector GRID_SIZE;
    Vector GRID_MIN;

};


int main( int argc, char **argv )
{
    // il ne reste plus qu'a creer un objet application et la lancer 
    TP tp;
    tp.run();
    
    return 0;
}
