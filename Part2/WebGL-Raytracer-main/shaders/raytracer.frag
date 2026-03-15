#version 300 es
precision highp float;
precision highp int;

struct Camera {
    vec3 pos;
    vec3 forward;
    vec3 right;
    vec3 up;
};

struct Plane {
    vec3 point;
    vec3 normal;
    vec3 color;
};

struct Sphere {
    vec3 center;
    float radius;
    vec3 color;
    int type; // 0: opaque, 1: reflective, 2: refractive
};

struct Light {
    vec3 position;
    vec3 direction;
    vec3 color;
    float shininess;
    float cutoff; // if > 0.0 then spotlight else directional light
};

struct HitInfo {
    vec3 rayOrigin;
    vec3 rayDir;
    float t;
    vec3 baseColor;
    int inside; // 1 if inside the sphere, 0 otherwise
    vec3 hitPoint;
    vec3 normal;
    int type; // 0: diffuse, 1: reflective
};

const int TYPE_DIFFUSE = 0;
const int TYPE_REFLECTIVE = 1;
const int TYPE_REFRACTIVE = 2;

const int MAX_SPHERES = 16;
const int MAX_LIGHTS = 4;
const int MAX_DEPTH = 5;

in vec2 vUV;
out vec4 FragColor;

uniform float uTime;
uniform ivec2 uResolution; // width and height of canvas


uniform Camera cam;
uniform Sphere uSpheres[MAX_SPHERES];
uniform int uNumSpheres;

uniform Light uLights[MAX_LIGHTS];
uniform int uNumLights;

uniform Plane uPlane;

vec3 checkerboardColor(vec3 rgbColor, vec3 hitPoint) {
    // Checkerboard pattern
    float scaleParameter = 2.0;
    float checkerboard = 0.0;
    if (hitPoint.x < 0.0) {
    checkerboard += floor((0.5 - hitPoint.x) / scaleParameter);
    }
    else {
    checkerboard += floor(hitPoint.x / scaleParameter);
    }
    if (hitPoint.z < 0.0) {
    checkerboard += floor((0.5 - hitPoint.z) / scaleParameter);
    }
    else {
    checkerboard += floor(hitPoint.z / scaleParameter);
    }
    checkerboard = (checkerboard * 0.5) - float(int(checkerboard * 0.5));
    checkerboard *= 2.0;
    if (checkerboard > 0.5) {
    return 0.5 * rgbColor;
    }
    return rgbColor;
}

// --- Helper Functions ---

float intersectPlane(vec3 ro, vec3 rd, Plane p) {
    float denom = dot(p.normal, rd);
    if (abs(denom) > 0.0001) {
        float t = dot(p.point - ro, p.normal) / denom;
        if (t > 0.001) return t;
    }
    return -1.0;
}

float intersectSphere (vec3 ro, vec3 rd, Sphere s) {
    vec3 oc = ro - s.center;
    float b = dot(oc, rd);
    float c = dot(oc, oc) - s.radius * s.radius;
    float h = b * b - c;
    if (h < 0.0) return -1.0;
    float t = -b - sqrt(h);
    if (t > 0.001) return t;
    t = -b + sqrt(h);
    if (t > 0.001) return t;
    return -1.0;

}

// Check if a point is in shadow
float getShadow(vec3 ro, vec3 lightDir, float maxDist) {
    for (int i = 0; i < MAX_SPHERES; i++) {
        if (i >= uNumSpheres) break;
        float t = intersectSphere(ro, lightDir, uSpheres[i]);
        if (t > 0.001 && t < maxDist) {
            return 0.0; // Shadowed
        }
    }
    return 1.0; // Lit
}

// replace void to your hit data type
/* intersects scene. gets ray origin and direction, returns hit data*/
HitInfo intersectScene(vec3 rayOrigin, vec3 rayDir) {
    HitInfo info;
    info.t = 1000.0; // Initialize with a large number
    info.rayOrigin = rayOrigin;
    info.rayDir = rayDir;
    info.type = -1; // means no hit

    // 1. Check Plane
    float tPlane = intersectPlane(rayOrigin, rayDir, uPlane);
    if (tPlane > 0.0 && tPlane < info.t) {
        info.t = tPlane;
        info.hitPoint = rayOrigin + rayDir * tPlane;
        info.normal = uPlane.normal;
        info.baseColor = checkerboardColor(uPlane.color, info.hitPoint);
        info.type = TYPE_DIFFUSE;
        info.inside = 0;
    }

    // 2. Check Spheres
    for (int i = 0; i < MAX_SPHERES; i++) {
        if (i >= uNumSpheres) break;

        float tSphere = intersectSphere(rayOrigin, rayDir, uSpheres[i]);
        if (tSphere > 0.0 && tSphere < info.t) {
            info.t = tSphere;
            info.hitPoint = rayOrigin + rayDir * tSphere;
            info.normal = normalize(info.hitPoint - uSpheres[i].center);
            info.baseColor = uSpheres[i].color;
            info.type = uSpheres[i].type;

            // Check if we are inside the sphere
            if (dot(rayDir, info.normal) > 0.0) {
                info.normal = -info.normal;
                info.inside = 1;
            } else {
                info.inside = 0;
            }
        }
    }
    return info;

}

// replace int to your hit data type
/* calculates color based on hit data and uv coordinates */
vec3 calcColor(HitInfo hitInfo) {
    vec3 totalColor = vec3(0.0);
    vec3 throughput = vec3(1.0); // How much light passes to next bounce
    
    // Iterative Ray Tracing Loop
    for (int depth = 0; depth < MAX_DEPTH; depth++) {

        // If no hit, we hit the backround which is black
        if (hitInfo.type == -1) {
            break;
        }

        vec3 viewDir = normalize(cam.pos - hitInfo.hitPoint);
        vec3 N = normalize(hitInfo.normal);

        // Lighting calculation
        if (hitInfo.type == TYPE_DIFFUSE || hitInfo.type == TYPE_REFLECTIVE) {

            vec3 diffuseAccum = vec3(0.0);
            vec3 specularAccum = vec3(0.0);

            // Ambient
            vec3 ambient = 0.1 * hitInfo.baseColor;

            for (int i = 0; i < MAX_LIGHTS; i++) {
                if (i >= uNumLights) break;

                vec3 L;
                float distToLight;
                float attenuation = 1.0;
                // Handle Directional vs Spolight
                if (uLights[i].cutoff <= 0.0) {
                    
                    L = normalize(-uLights[i].direction);
                    distToLight = 10000.0;
                } else {

                    L = normalize(uLights[i].position - hitInfo.hitPoint);
                    distToLight = length(uLights[i].position - hitInfo.hitPoint);

                    float theta = dot(L, normalize(-uLights[i].direction));
                    if (theta < uLights[i].cutoff) {
                        attenuation = 0.0;
                    }
                }

                if (attenuation > 0.0) {
                    // Shadow Check
                    // Offset origing slightly to avoid self shadowing

                    float shadowFactor = getShadow(hitInfo.hitPoint + N * 0.001, L, distToLight);

                    if (shadowFactor > 0.5) {
                        // Diffuse
                        float diff = max(dot(N, L), 0.0);
                        diffuseAccum += diff * uLights[i].color * attenuation;

                        // Specular
                        vec3 R = reflect(-L, N);
                        float spec = pow(max(dot(viewDir, R), 0.0), uLights[i].shininess);
                        specularAccum += spec * uLights[i].color * attenuation;
                    }
                }
            }

            vec3 colorComponent = ambient + (diffuseAccum * hitInfo.baseColor) + specularAccum;
            if (hitInfo.type == TYPE_DIFFUSE) {
                totalColor += throughput * colorComponent;
                break; // Diffuse surfaces absorb the ray, stop bouncing
            }
            else if (hitInfo.type == TYPE_REFLECTIVE) {
                totalColor += throughput * colorComponent * 0.1;
                throughput *= 0.9;
            }
        }

        // Next ray generation

        vec3 nextOrigin;
        vec3 nextDir;

        if (hitInfo.type == TYPE_REFLECTIVE) {
            // Reflection
            nextDir = reflect(hitInfo.rayDir, hitInfo.normal);
            nextOrigin = hitInfo.hitPoint + hitInfo.normal * 0.001;
        }
        else if (hitInfo.type == TYPE_REFRACTIVE) {
            // Refraction
            float ior = 1.5;
            float eta = (hitInfo.inside == 1) ? ior : (1.0 / ior);

            nextDir = refract(hitInfo.rayDir, hitInfo.normal, eta);

            if (length(nextDir) == 0.0) {
                nextDir = reflect(hitInfo.rayDir, hitInfo.normal);
                nextOrigin = hitInfo.hitPoint + hitInfo.normal * 0.001;
            } else {
                nextOrigin = hitInfo.hitPoint - hitInfo.normal * 0.001;
            }

            throughput *= hitInfo.baseColor;
        }
        hitInfo = intersectScene(nextOrigin, nextDir);
    }
    return totalColor;
}

/* scales UV coordinates based on resolution
 * uv given uv are [0, 1] range
 * returns new coordinates where y range [-1, 1] and x scales according to window resolution
 */
vec2 scaleUV(vec2 uv) {
    // Convert [0,1] to [-1,1]
    vec2 ndc = uv * 2.0 - 1.0;

    // Correct aspect ratio
    float aspect = float(uResolution.x) / float(uResolution.y);
    ndc.x *= aspect;

    return ndc; 
}

void main() {
    vec2 uv = scaleUV(vUV);
    vec3 rayDir = normalize(cam.forward + uv.x * cam.right + uv.y * cam.up);

    HitInfo hitInfo = intersectScene(cam.pos, rayDir);

    vec3 color = calcColor(hitInfo);

    FragColor = vec4(color, 1.0);
}