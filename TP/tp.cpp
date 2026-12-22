
//! \file tp.cpp code de depart minimaliste


#include "wavefront.h"
#include "texture.h"

#include "draw.h"        
#include "app_camera.h"        // classe Application a deriver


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
    
    // creation des objets de l'application
    int init( )
    {
        camera().lookat(Point(0, 0, 0), 30.0f);

        m_objet= read_mesh("data/house.obj");

        vao = 0;

        vboUV = 0;
        vboPos = 0;
        vboNormals = 0;

        texture = 0;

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

        //TODO ajouter la verification des indexes
        if (m_objet.index_count() > 0)
            // maillage indexé
        else
            // sommets non indexés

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
        //TODO for each texture
        glGenTextures(1, &texture);
        glBindTexture(GL_TEXTURE_2D, texture);
        
        //Wraping parameters
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_REPEAT);	
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_REPEAT);

        //Filtering parameters
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
        ImageData image= read_image_data("data/house-RGBA.png");
        glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA, image.width, image.height, 0, GL_RGBA, GL_UNSIGNED_BYTE, image.data());
        glGenerateMipmap(GL_TEXTURE_2D);
        glBindTexture(GL_TEXTURE_2D, 0);

        //*SHADER
        shader = read_program("shaders/Texture.glsl");
        if(!program_ready(shader))
        {
            program_print_errors(shader, "shaders/Texture.glsl");
            return -1;
        }
     
        
        // etat openGL par defaut
        glClearColor(0.f, 0.f, 0.f, 1.f);        // couleur par defaut de la fenetre
        
        glClearDepth(1.f);                          // profondeur par defaut
        glDepthFunc(GL_LESS);                       // ztest, conserver l'intersection la plus proche de la camera
        glEnable(GL_DEPTH_TEST);                    // activer le ztest
        glEnable(GL_BLEND);
        glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);

        return 0;   // pas d'erreur, sinon renvoyer -1
    }
    
    // destruction des objets de l'application
    int quit( )
    {
        m_objet.release();
        release_program(shader);
        release_buffers(vao);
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

        //TODO for each material

        glActiveTexture(GL_TEXTURE0);
        //TODO glBindTexture(GL_TEXTURE_2D, texture); ici  besoin on a pas une seule texture
        int textLocation = glGetUniformLocation(shader, "diffuse_color");
        glUniform1i(textLocation, 0);

        int light_pos_location = glGetUniformLocation(shader, "light_pos");
        glUniform3f(light_pos_location, 128.0f, 200.0f, 128.0f);

        Transform mvp = projection * view * model;
        int mvpLocation = glGetUniformLocation(shader, "mvpMatrix");
        glUniformMatrix4fv(
            mvpLocation,
            1,
            GL_TRUE,
            mvp.data()
        );

        glBindVertexArray(vao);
        glDrawArrays(
            GL_TRIANGLES,
            0,
            m_objet.vertex_count()
        );
        
        return 1;
    }

protected:
    Mesh m_objet;
    //TODO liste de texture
    GLuint vao, vboPos, vboUV, vboNormals, texture, shader;
};


int main( int argc, char **argv )
{
    // il ne reste plus qu'a creer un objet application et la lancer 
    TP tp;
    tp.run();
    
    return 0;
}
