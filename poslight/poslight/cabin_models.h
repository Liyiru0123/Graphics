#pragma once
// Mountain Cabin | GLB integration assisted by OpenAI Codex, 2026-12-25.
// External libraries, unmodified: Johannes Kuhlmann, cgltf 1.15 (MIT),
// https://github.com/jkuhlmann/cgltf/tree/v1.15 and Sean Barrett et al.,
// bundled stb_image 2.14, https://github.com/nothings/stb (PNG decoding).
// Cat: Vuena, CC0 https://vuena.itch.io/blocky-pets-free
// Wardrobe: see Source/tools/make_wardrobe.py and the report References.
#include <memory>
#include <stdexcept>
#include <cstring>
#include <glm/gtc/quaternion.hpp>
#include <glm/gtc/type_ptr.hpp>
// MSVC flags ISO C string functions used inside the unchanged dependency.
#ifdef _MSC_VER
#pragma warning(push)
#pragma warning(disable:4996)
#endif
#define CGLTF_IMPLEMENTATION
#include "cgltf.h"
#ifdef _MSC_VER
#pragma warning(pop)
#endif
#define STB_IMAGE_IMPLEMENTATION
#define STBI_ONLY_PNG
#include <stb_image.h>

namespace cabin {
struct AssetVertex {
    glm::vec3 position, normal, colour;
    glm::vec2 uv;
    glm::vec4 joints, weights;
};

// Decode the embedded base colour PNG without flipping glTF texture coordinates.
inline GLuint catTexture(const cgltf_material* material){
    auto texture=material?material->pbr_metallic_roughness.base_color_texture.texture:nullptr;
    auto image=texture?texture->image:nullptr;
    auto view=image?image->buffer_view:nullptr;
    if(!view) throw std::runtime_error("Cat has no embedded albedo");
    int width,height,channels;
    auto pixels=stbi_load_from_memory(cgltf_buffer_view_data(view),int(view->size),
                                      &width,&height,&channels,4);
    if(!pixels) throw std::runtime_error("Invalid cat albedo PNG");
    GLuint id;
    glGenTextures(1,&id);
    glBindTexture(GL_TEXTURE_2D,id);
    glTexImage2D(GL_TEXTURE_2D,0,GL_SRGB8_ALPHA8,width,height,0,GL_RGBA,GL_UNSIGNED_BYTE,pixels);
    stbi_image_free(pixels);
    glGenerateMipmap(GL_TEXTURE_2D);
    glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_MIN_FILTER,GL_LINEAR_MIPMAP_LINEAR);
    glBindTexture(GL_TEXTURE_2D,0);
    return id;
}

struct Model {
    GLuint array=0,vertices=0,elements=0,texture=0;
    GLsizei count=0;
    std::unique_ptr<cgltf_data,decltype(&cgltf_free)> file{nullptr,cgltf_free};
    cgltf_skin* skin=nullptr;
    glm::mat4 inverseBind[32],palette[32];

    // Both supplied GLBs have one indexed primitive in the requested mesh.
    void load(const char* path,const char* name,bool animated){
        cgltf_options options{};
        cgltf_data* raw=nullptr;
        if(cgltf_parse_file(&options,path,&raw)!=cgltf_result_success)
            throw std::runtime_error(std::string("Cannot open or parse ")+path);
        file.reset(raw);
        if(raw->buffers_count!=1 || raw->buffers[0].uri ||
           cgltf_load_buffers(&options,raw,path)!=cgltf_result_success ||
           cgltf_validate(raw)!=cgltf_result_success)
            throw std::runtime_error(std::string("Invalid GLB buffers in ")+path);
        cgltf_node* node=nullptr;
        for(size_t i=0;i<raw->nodes_count;++i){
            auto mesh=raw->nodes[i].mesh;
            if(mesh && mesh->name && !std::strcmp(mesh->name,name)) node=&raw->nodes[i];
        }
        if(!node || node->mesh->primitives_count!=1)
            throw std::runtime_error(std::string("Expected mesh missing in ")+path);
        auto& prim=node->mesh->primitives[0];
        if(!prim.attributes_count || !prim.indices || prim.type!=cgltf_primitive_type_triangles)
            throw std::runtime_error("Expected indexed triangles");
        std::vector<AssetVertex> data(prim.attributes[0].data->count);
        auto read=[&](cgltf_attribute_type semantic,int channels,size_t offset){
            auto attr=cgltf_find_accessor(&prim,semantic,0);
            if(!attr || attr->count!=data.size() || cgltf_num_components(attr->type)!=channels)
                throw std::runtime_error(std::string("Missing or invalid attribute in ")+path);
            for(size_t i=0;i<data.size();++i){
                auto dest=reinterpret_cast<float*>(reinterpret_cast<char*>(&data[i])+offset);
                if(!cgltf_accessor_read_float(attr,i,dest,channels))
                    throw std::runtime_error("Unsupported vertex format");
            }
        };
        read(cgltf_attribute_type_position,3,offsetof(AssetVertex,position));
        read(cgltf_attribute_type_normal,3,offsetof(AssetVertex,normal));
        if(animated){
            skin=node->skin;
            if(!skin || !skin->inverse_bind_matrices || skin->joints_count>32 || !raw->animations_count)
                throw std::runtime_error("Missing or unsupported cat rig");
            read(cgltf_attribute_type_texcoord,2,offsetof(AssetVertex,uv));
            read(cgltf_attribute_type_joints,4,offsetof(AssetVertex,joints));
            read(cgltf_attribute_type_weights,4,offsetof(AssetVertex,weights));
            for(const auto& v:data) for(int j=0;j<4;++j)
                if(v.joints[j]<0 || v.joints[j]>=skin->joints_count)
                    throw std::runtime_error("Invalid joint index");
            for(size_t j=0;j<skin->joints_count;++j)
                cgltf_accessor_read_float(skin->inverse_bind_matrices,j,&inverseBind[j][0][0],16);
            texture=catTexture(prim.material);
        } else read(cgltf_attribute_type_color,3,offsetof(AssetVertex,colour));

        std::vector<GLuint> indices(prim.indices->count);
        for(size_t i=0;i<indices.size();++i)
            indices[i]=GLuint(cgltf_accessor_read_index(prim.indices,i));
        count=GLsizei(indices.size());
        glGenVertexArrays(1,&array);
        glBindVertexArray(array);
        glGenBuffers(1,&vertices);
        glBindBuffer(GL_ARRAY_BUFFER,vertices);
        glBufferData(GL_ARRAY_BUFFER,sizeof(AssetVertex)*data.size(),data.data(),GL_STATIC_DRAW);
        glGenBuffers(1,&elements);
        glBindBuffer(GL_ELEMENT_ARRAY_BUFFER,elements);
        glBufferData(GL_ELEMENT_ARRAY_BUFFER,sizeof(GLuint)*indices.size(),indices.data(),GL_STATIC_DRAW);
        auto attribute=[](GLuint slot,int n,size_t offset){
            glEnableVertexAttribArray(slot);
            glVertexAttribPointer(slot,n,GL_FLOAT,GL_FALSE,sizeof(AssetVertex),(const void*)offset);
        };
        attribute(0,3,offsetof(AssetVertex,position));
        attribute(1,3,offsetof(AssetVertex,normal));
        attribute(2,3,offsetof(AssetVertex,colour));
        attribute(3,2,offsetof(AssetVertex,uv));
        attribute(4,4,offsetof(AssetVertex,joints));
        attribute(5,4,offsetof(AssetVertex,weights));
        glBindVertexArray(0);
        glBindBuffer(GL_ARRAY_BUFFER,0);
        std::printf("Loaded %s | %zu vertices, %d triangles, %zu joints\n",
                    path,data.size(),count/3,skin?skin->joints_count:size_t(0));
    }

    // Sample a LINEAR or STEP glTF track. Rotations take the shorter spherical arc.
    static void sample(const cgltf_animation_channel& channel,float t,float blend){
        auto& sampler=*channel.sampler;
        auto key=[&](size_t i){
            float time=0;
            cgltf_accessor_read_float(sampler.input,i,&time,1);
            return time;
        };
        size_t hi=0;
        while(hi+1<sampler.input->count && key(hi)<=t) ++hi;
        size_t lo=hi?hi-1:hi;
        float u=hi==lo?0.f:glm::clamp((t-key(lo))/(key(hi)-key(lo)),0.f,1.f);
        if(sampler.interpolation==cgltf_interpolation_type_step && u<1.f) u=0.f;
        float a[4]={},b[4]={};
        cgltf_accessor_read_float(sampler.output,lo,a,4);
        cgltf_accessor_read_float(sampler.output,hi,b,4);
        auto node=channel.target_node;
        if(channel.target_path==cgltf_animation_path_type_rotation){
            auto q=glm::normalize(glm::slerp(glm::make_quat(a),glm::make_quat(b),u));
            if(blend<1.f) q=glm::slerp(glm::make_quat(node->rotation),q,blend);
            std::memcpy(node->rotation,glm::value_ptr(q),sizeof(a));
        } else {
            auto dst=channel.target_path==cgltf_animation_path_type_scale?node->scale:node->translation;
            for(int i=0;i<3;++i) dst[i]=glm::mix(dst[i],a[i]+u*(b[i]-a[i]),blend);
        }
    }

    // Each bundled clip contains all 19 joints. Compute world-space joint matrices
    // once for both passes. The scene model matrix is applied separately in GLSL.
    void sampleClip(const char* clip,float seconds,bool jump,float blend){
        for(size_t i=0;i<file->animations_count;++i){
            auto& anim=file->animations[i];
            if(!anim.name || std::strcmp(anim.name,clip)) continue;
            float duration=anim.samplers[0].input->max[0];
            float t=jump?duration*seconds:std::fmod(seconds,duration);
            for(size_t k=0;k<anim.channels_count;++k) sample(anim.channels[k],t,blend);
            return;
        }
        throw std::runtime_error(std::string("Missing cat animation ")+clip);
    }

    // Lift the tucked muzzle about the head pivot. Apply in parent space so
    // the ears, eyelids and jaw inherit the same tilt from the Head joint.
    void liftSleepingHead(float blend){
        for(size_t i=0;i<skin->joints_count;++i){
            auto head=skin->joints[i];
            if(!head->name || std::strcmp(head->name,"Head") || !head->parent) continue;
            glm::mat4 parent;
            cgltf_node_transform_world(head->parent,&parent[0][0]);
            glm::vec3 right=glm::normalize(glm::inverse(glm::mat3(parent))*
                glm::vec3(std::cos(.967f),0,-std::sin(.967f)));
            auto rotation=glm::angleAxis(-.64f*blend,right)*glm::make_quat(head->rotation);
            std::memcpy(head->rotation,glm::value_ptr(rotation),sizeof(head->rotation));
            break;
        }
    }

    // Both render passes use the same blended pose and inverse bind matrices.
    void animate(const char* clip,float seconds,bool jump,float blend=1.f){
        if(blend<1.f) sampleClip("jump",0,true,1.f);
        sampleClip(clip,seconds,jump,blend);
        if(!std::strcmp(clip,"sleep")) liftSleepingHead(blend);
        for(size_t j=0;j<skin->joints_count;++j){
            glm::mat4 world;
            cgltf_node_transform_world(skin->joints[j],&world[0][0]);
            palette[j]=world*inverseBind[j];
        }
    }

    // Share the cabin program, preserving its active shadow texture unit.
    void draw(GLuint shader,const glm::mat4& model) const {
        glUniform1i(glGetUniformLocation(shader,"asset"),skin?2:1);
        glUniformMatrix4fv(glGetUniformLocation(shader,"model"),1,GL_FALSE,&model[0][0]);
        if(skin){
            glUniformMatrix4fv(glGetUniformLocation(shader,"bones[0]"),GLsizei(skin->joints_count),
                               GL_FALSE,&palette[0][0][0]);
            glActiveTexture(GL_TEXTURE2);
            glBindTexture(GL_TEXTURE_2D,texture);
        }
        glBindVertexArray(array);
        glDrawElements(GL_TRIANGLES,count,GL_UNSIGNED_INT,nullptr);
        if(skin){
            glBindTexture(GL_TEXTURE_2D,0);
            glActiveTexture(GL_TEXTURE3);
        }
        glUniform1i(glGetUniformLocation(shader,"asset"),0);
    }
};
} // namespace cabin
