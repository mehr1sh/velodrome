#version 330 core

in vec3 FragPos;
in vec3 Normal;
in vec2 TexCoord;

out vec4 FragColor;

// ---- Material ----
uniform sampler2D diffuseMap;
uniform float     shininess;
uniform vec3      specularColor;

// ---- Directional light (sun) ----
struct DirLight {
    vec3 direction;
    vec3 ambient;
    vec3 diffuse;
    vec3 specular;
};
uniform DirLight dirLight;

// ---- Point lights (building lamps + headlights) ----
#define MAX_POINT_LIGHTS 16
struct PointLight {
    vec3  position;
    vec3  direction;
    float cutOff;
    float outerCutOff;
    vec3  color;
    float constant;
    float linear;
    float quadratic;
};
uniform PointLight pointLights[MAX_POINT_LIGHTS];
uniform int        numPointLights;

// ---- Camera ----
uniform vec3 viewPos;

// ---- Bullet time desaturation ----
uniform float bulletTimeFactor;
uniform float nightFactor; // 0=Day, 1=Night // 0.0 = normal, 1.0 = fully desaturated

// ---- Helpers ----
vec3 calcDirLight(DirLight light, vec3 normal, vec3 viewDir, vec3 texColor)
{
    vec3 lightDir = normalize(-light.direction);
    // Diffuse
    float diff = max(dot(normal, lightDir), 0.0);
    // Blinn-Phong specular
    vec3 halfDir = normalize(lightDir + viewDir);
    float spec = pow(max(dot(normal, halfDir), 0.0), shininess);

    vec3 ambient  = light.ambient  * texColor;
    vec3 diffuse  = light.diffuse  * diff * texColor;
    vec3 specular = light.specular * spec * specularColor;
    return ambient + diffuse + specular;
}

vec3 calcSpotLight(PointLight light, vec3 normal, vec3 fragPos, vec3 viewDir, vec3 texColor)
{
    vec3  lightDir = normalize(light.position - fragPos);
    
    // spotlight intensity
    float theta = dot(lightDir, normalize(-light.direction)); 
    float epsilon = light.cutOff - light.outerCutOff;
    float intensity = clamp((theta - light.outerCutOff) / epsilon, 0.0, 1.0);
    
    float dist     = length(light.position - fragPos);
    float atten    = 1.0 / (light.constant + light.linear * dist + light.quadratic * dist * dist);

    float diff  = max(dot(normal, lightDir), 0.0);
    vec3  halfDir = normalize(lightDir + viewDir);
    float spec  = pow(max(dot(normal, halfDir), 0.0), shininess);

    vec3 ambient  = 0.05 * light.color * texColor;
    vec3 diffuse  = diff * light.color * texColor;
    vec3 specular = spec * light.color * specularColor;
    
    return (ambient + diffuse + specular) * atten * intensity;
}

void main()
{
    vec3 texColor = texture(diffuseMap, TexCoord).rgb;
    vec3 norm     = normalize(Normal);
    vec3 viewDir  = normalize(viewPos - FragPos);

    // Directional
    vec3 result = calcDirLight(dirLight, norm, viewDir, texColor);

    // Point lights (spotlights)
    for (int i = 0; i < numPointLights && i < MAX_POINT_LIGHTS; i++) {
        result += calcSpotLight(pointLights[i], norm, FragPos, viewDir, texColor);
    }
    
    // Fog calculation: drastically increased bounds to prevent 'glitched' washout
    float distToCam = length(viewPos - FragPos);
    float fogFactor = clamp((distToCam - 180.0) / 300.0, 0.0, 1.0);
    // Fog color matches the sky: darker at night
    vec3 fogColor = mix(vec3(0.2, 0.3, 0.4), vec3(0.01, 0.01, 0.05), nightFactor);
    result = mix(result, fogColor, fogFactor); 

    // Bullet-time: lerp toward greyscale (original effect)
    float grey = dot(result, vec3(0.299, 0.587, 0.114));
    result = mix(result, vec3(grey), bulletTimeFactor * 0.6);

    FragColor = vec4(result, 1.0);
}
