#include <iostream>
#include <fstream>
#include <sstream>
#include <vector>
#include <string>
#include <cmath>
#include <limits>
#include <algorithm>

#include <Light.h>
#include <Ambient.h>
#include <Spotlight.h>
#include <DirectionalLight.h>
#include "Object.h"
#include <Sphere.h>
#include <Plane.h>
#include <Ray.h>
#include <Intersection.h>

#include "stb/stb_image_write.h"

using namespace std;

// --- Global Variables ---
Vec3 g_eye;
Vec3 g_forward;
Vec3 g_up;
Vec3 g_right;
float g_screenDist = 0;
float g_screenHeight = 0;
float g_screenWidth = 0;

// Helper to reset globals between scenes
void resetGlobals() {
    g_eye = Vec3(0);
    g_forward = Vec3(0, 0, -1);
    g_up = Vec3(0, 1, 0);
    g_right = Vec3(1, 0, 0);
    
    // Default values to prevent issues if file is missing params
    g_screenDist = 10.0f;       
    g_screenHeight = 10.0f;
    g_screenWidth = 0;
}

static bool isNoHit(const Vec3& p) {
    return std::isinf(p.x) || std::isinf(p.y) || std::isinf(p.z);
}

// --- Parsing Functions ---
void parse_line(const string& line, vector<Light*>& lights, vector<Object*>& objects, Vec3& ambient) {
    stringstream ss(line);
    char type;
    ss >> type;
    vector<float> values;
    float val;
    while (ss >> val) values.push_back(val);

    switch (type) {
    case 'e': 
        g_eye = glm::vec3(values[0], values[1], values[2]); 
        if (values.size() > 3) g_screenDist = values[3]; 
        break;
    case 'u': 
        g_up = glm::vec3(values[0], values[1], values[2]); 
        if (values.size() > 3) g_screenHeight = values[3]; 
        break;
    case 'f': g_forward = glm::vec3(values[0], values[1], values[2]); break;
    case 'a': ambient = Vec3(values[0], values[1], values[2]); break;
    case 'd':
        if(values[3] == 0.0f) lights.push_back(new Directional(glm::vec3(values[0], values[1], values[2])));
        else lights.push_back(new Spotlight(glm::vec3(values[0], values[1], values[2])));
        break;
    case 'p':
        for(Light* light : lights) {
            if(light->is_spotlight()) {
                auto* spot = dynamic_cast<Spotlight*>(light);
                if(spot->get_angle() == -1.0f) {
                   spot->set_angle(values[3]); spot->set_point(glm::vec3(values[0], values[1], values[2])); break;
                }
            }
        }
        break;
    case 'i':
        for(Light* light : lights) {
            if(!light->is_ambient() && !light->isIntensitySet()){ light->set_intensity(values[0], values[1], values[2]); break; }    
        }
        break;
    case 'o': case 'r': case 't':
        opticalT optType;
        if(type == 'o') optType = NORMAL; else if(type == 'r') optType = REFLECTIVE; else optType = TRANSPARENT;
        if(values[3] > 0) objects.push_back(new Sphere(glm::vec3(values[0], values[1], values[2]), values[3], optType));
        else objects.push_back(new Plane(glm::vec3(values[0], values[1], values[2]), values[3], optType));
        break;
    case 'c':
        for(Object* obj : objects) {
            if(!obj->is_rgb_set()) { obj->set_rgb(values[0], values[1], values[2], values[3]); break; }
        }
        break;
    default: break;
    }
}

int parse(const string& filename, vector<Light*>& lights, vector<Object*>& objects, Vec3& ambient) {
    ifstream inputFile(filename);
    if (!inputFile.is_open()) return -1;
    string line;
    while (getline(inputFile, line)) {
        if (line.empty()) continue;
        parse_line(line, lights, objects, ambient);
    }
    return 0;
}

// --- Camera Setup ---
void initCamera(int W, int H) {
    g_forward = glm::normalize(g_forward);
    g_up = glm::normalize(g_up);
    g_right = glm::normalize(glm::cross(g_forward, g_up));
    float aspectRatio = (float)W / H;
    g_screenWidth = g_screenHeight * aspectRatio;
}

Ray buildRay(int i, int j, int W, int H) {
    Vec3 screenCenter = g_eye + (g_forward * g_screenDist);
    // Map pixels to screen plane coordinates
    float u = (i + 0.5f) / W - 0.5f; 
    float v = 0.5f - (j + 0.5f) / H; 
    Vec3 P = screenCenter + (g_right * (u * g_screenWidth)) + (g_up * (v * g_screenHeight));
    Vec3 dir = glm::normalize(P - g_eye);
    return Ray(g_eye, dir);
}

// --- Hit & Shadow Logic ---
static bool findClosestHit(const Ray& ray, const std::vector<Object*>& objects, const Vec3& startPoint, Object*& hitObj, Vec3& hitPoint) {
    float tMin = std::numeric_limits<float>::infinity();
    hitObj = nullptr;
    for (Object* obj : objects) {
        Vec3 p = obj->get_intersection(ray);
        if (isNoHit(p)) continue;
        float t = glm::length(p - startPoint);
        if (t > 0.001f && t < tMin) { tMin = t; hitObj = obj; hitPoint = p; }
    }
    return hitObj != nullptr;
}

bool inShadow(const Vec3& hitPoint, const Vec3& L, const float distToLight, const std::vector<Object*>& objects) {
    Ray shadowRay(hitPoint + L * 0.01f, L); 
    for (Object* obj : objects) {
        Vec3 p = obj->get_intersection(shadowRay);
        if (!isNoHit(p)) {
            float t = glm::length(p - hitPoint);
            if (t < distToLight) return true; 
        }
    }
    return false;
}

Vec3 checkerboardColor(Vec3 rgbColor, Vec3 hitPoint, Vec3 normal) {
    float scaleParameter = 0.5f;
    float checkerboard = 0;
    
    if (hitPoint.x < 0) {
        checkerboard += floor((0.5 - hitPoint.x) / scaleParameter);
    } else {
        checkerboard += floor(hitPoint.x / scaleParameter);
    }
    if (hitPoint.y < 0) {
        checkerboard += floor((0.5 - hitPoint.y) / scaleParameter);

    } else {
        checkerboard += floor(hitPoint.y / scaleParameter);
    }
    checkerboard = (checkerboard * 0.5) - int(checkerboard * 0.5);
    checkerboard *= 2;

    if (checkerboard > 0.5) {
        return 0.5f * rgbColor;
    }
    return rgbColor;
}

Vec3 get_object_color(Object* obj, const Vec3& P) {
    if (dynamic_cast<Plane*>(obj)) {
        return checkerboardColor(obj->get_rgb(), P, obj->get_normal(P));
    }
    return obj->get_rgb();
}

// --- Lighting Math ---
glm::vec3 calc_diffuse(Object* obj, const glm::vec3& P, Light* light, const glm::vec3& L) {
    glm::vec3 N = glm::normalize(obj->get_normal(P));
    float NL = glm::max(glm::dot(N, L), 0.0f);
    return get_object_color(obj, P) * NL * light->get_intensity();
}

glm::vec3 calc_specular(Object* obj, const glm::vec3& P, const glm::vec3& eye, Light* light, const glm::vec3& L) {
    glm::vec3 N = glm::normalize(obj->get_normal(P));
    glm::vec3 V = glm::normalize(eye - P);
    glm::vec3 R = glm::normalize(glm::reflect(-L, N));
    float VR = glm::max(glm::dot(V, R), 0.0f);
    float spec = glm::pow(VR, obj->get_shininess());
    glm::vec3 Ks(0.7f, 0.7f, 0.7f);
    return Ks * spec * light->get_intensity();
}

Vec3 getLighting(Object* hitObj, const Vec3& P, const Vec3& eye, const Vec3& ambient, const std::vector<Light*>& lights, const std::vector<Object*>& objects) {
    Vec3 color = get_object_color(hitObj, P) * ambient; 
    for (Light* light : lights) {
        if (light->is_ambient()) continue;
        Vec3 L;
        float distToLight;
        if (light->is_spotlight()) {
            auto* s = dynamic_cast<Spotlight*>(light);
            Vec3 dirToLight = s->get_point() - P;
            distToLight = glm::length(dirToLight);
            L = glm::normalize(dirToLight);
            Vec3 D = glm::normalize(s->get_direction());
            float cosTheta = glm::dot(-L, D);
            if (cosTheta < s->get_angle()) continue; 
        } else {
            L = glm::normalize(-light->get_direction());
            distToLight = std::numeric_limits<float>::infinity();
        }
        if (inShadow(P, L, distToLight, objects)) continue;
        color += calc_diffuse(hitObj, P, light, L);
        color += calc_specular(hitObj, P, eye, light, L);
    }
    return color;
}

// --- Trace Ray (Recursion) ---
Vec3 traceRay(const Ray& ray, const std::vector<Object*>& objects, const std::vector<Light*>& lights, const Vec3& ambient, int depth) {
    if (depth > 5) return Vec3(0,0,0); 
    
    Object* hitObj = nullptr;
    Vec3 hitPoint;
    
    if (!findClosestHit(ray, objects, ray.get_startP(), hitObj, hitPoint)) {
        return Vec3(0,0,0); // Background color black
    }

    // --- REFLECTION ---
    if (hitObj->is_reflective()) {
        Vec3 N = hitObj->get_normal(hitPoint);
        Vec3 V = ray.get_directionV();
        Vec3 R = glm::reflect(V, N);
        Ray reflectRay(hitPoint + R * 0.001f, R);
        return traceRay(reflectRay, objects, lights, ambient, depth + 1);
    }

    // --- TRANSPARENCY (Refraction) ---
    if (hitObj->is_transparent()) {
         Vec3 N = hitObj->get_normal(hitPoint);
         Vec3 V = ray.get_directionV();
         
         // 1. Refract Entering (Air -> Glass)
         float n1 = 1.0f; float n2 = 1.5f; 
         float eta = n1 / n2;
         Vec3 T_in = glm::refract(V, N, eta);
         
         if (glm::length(T_in) < 0.01f) {
             // Total internal reflection case (rare for Air->Glass, but possible for Glass->Air)
             T_in = glm::reflect(V, N); 
         }

         // 2. Traverse through sphere to find exit point
         // We cast a ray from just inside the surface in the direction of T_in
         Ray internalRay(hitPoint + T_in * 0.01f, T_in);
         
         // In a closed convex object like a sphere, the next intersection is the exit.
         // We can use the generic intersection method on the SAME object.
         Vec3 exitPoint = hitObj->get_intersection(internalRay);
         
         Vec3 finalColor(0,0,0);
         
         if (!isNoHit(exitPoint)) {
             // 3. Refract Exiting (Glass -> Air)
             // Normal at exit point points OUTWARD.
             Vec3 N_exit = hitObj->get_normal(exitPoint);
             // We need normal to point into the medium we are leaving (Glass)
             // Standard refract function expects N pointing towards the "from" side.
             // But usually it points out. So we invert it for the calculation.
             // Actually glm::refract expects N and I (incident). If I is inside, N should be inside?
             // Standard: N should be on the side of the origin of I. 
             // Since I is inside and N points out, we must invert N.
             Vec3 N_exit_inverted = -N_exit;
             
             eta = n2 / n1; // 1.5 -> 1.0
             Vec3 T_out = glm::refract(T_in, N_exit_inverted, eta);
             
             if (glm::length(T_out) < 0.01f) T_out = T_in; // Fallback

             // 4. Trace Scene from Exit
             Ray exitRay(exitPoint + T_out * 0.01f, T_out);
             finalColor = traceRay(exitRay, objects, lights, ambient, depth + 1);
         }

         // 5. Add Specular Highlight (Phong on the outer surface)
         Vec3 specularColor(0,0,0);
         for (Light* light : lights) {
             if (light->is_ambient()) continue;
             
             Vec3 L;
             if (light->is_spotlight()) {
                 L = glm::normalize(dynamic_cast<Spotlight*>(light)->get_point() - hitPoint);
             } else {
                 L = glm::normalize(-light->get_direction());
             }

             if (!inShadow(hitPoint, L, std::numeric_limits<float>::infinity(), objects)) {
                Vec3 R_light = glm::normalize(glm::reflect(-L, N));
                Vec3 V_eye = glm::normalize(ray.get_startP() - hitPoint);
                float specAngle = glm::max(glm::dot(R_light, V_eye), 0.0f);
                float specular = glm::pow(specAngle, hitObj->get_shininess());
                specularColor += Vec3(1,1,1) * specular * light->get_intensity(); 
             }
         }
         
         // Assignment says: Ignore material param (Ambient/Diffuse) for transparent objects.
         // Return Refracted Color + Specular Highlight
         return finalColor + specularColor; 
    }

    return getLighting(hitObj, hitPoint, ray.get_startP(), ambient, lights, objects);
}

// --- Main ---
static bool savePNG(const std::string& filename, int W, int H, const std::vector<unsigned char>& img) {
    int stride = W * 3;
    return stbi_write_png(filename.c_str(), W, H, 3, img.data(), stride) != 0;
}

int main()
{
    // Updated scene list
    vector<string> sceneFiles = { 
        "src/res/scenes/scene1.txt", 
        "src/res/scenes/scene2.txt", 
        "src/res/scenes/scene3.txt",
        "src/res/scenes/scene4.txt",
        "src/res/scenes/scene5.txt",
        "src/res/scenes/scene6.txt",
        "src/res/scenes/scene21.txt",
        "src/res/scenes/scene41.txt",
        "src/res/scenes/scene51.txt"

    };

    for (size_t i = 0; i < sceneFiles.size(); ++i) {
        string filepath = sceneFiles[i];
        cout << "--------------------------------------" << endl;
        cout << "Processing: " << filepath << endl;
        resetGlobals(); 
        
        vector<Light*> lights;
        vector<Object*> objects;
        Vec3 ambient(0.0f, 0.0f, 0.0f);

        if (parse(filepath, lights, objects, ambient) != 0) {
            cerr << "Failed to open: " << filepath << endl;
            continue;
        }

        int W = 800, H = 800;
        initCamera(W, H);

        vector<unsigned char> img(3 * W * H, 0);

        cout << "Rendering..." << endl;
        for (int j = 0; j < H; ++j) {
            for (int i = 0; i < W; ++i) {
                Ray ray = buildRay(i, j, W, H);
                Vec3 color = traceRay(ray, objects, lights, ambient, 0);
                color = glm::clamp(color, Vec3(0.0f), Vec3(1.0f));
                int idx = 3 * (j * W + i);
                img[idx]     = (unsigned char)(255 * color.x);
                img[idx + 1] = (unsigned char)(255 * color.y);
                img[idx + 2] = (unsigned char)(255 * color.z);
            }
        }
        
        string outName = "out" + to_string(i + 1) + ".png";

        if (!savePNG(outName, W, H, img)) cerr << "Failed to write " << outName << endl;
        else cout << "Saved: " << outName << endl;

        for (Light* light : lights) delete light;
        for (Object* obj : objects) delete obj;
    }
    cout << "--------------------------------------" << endl;
    return 0;
}