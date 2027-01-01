#version 330 core
#define NUM_LIGHTS 3

struct Light {
    vec3 pos;
    vec3 kD;
    vec3 kS;
    float falloff; // koliko brzo svetlo slabi sa rastojanjem (0 = ne slabi)
};

struct Material {
    vec3 kA;
    vec3 kD;
    vec3 kS;
    float shine;
};

in vec3 chNor;
in vec3 chFragPos;
in vec2 chUV;

out vec4 outCol;

uniform vec3 kA;

uniform Light uLights[NUM_LIGHTS];
uniform Material uMaterial;
uniform vec3 uViewPos;

uniform sampler2D uTex;
uniform float uAlpha; // providnost tela (1 = neprovidno)

void main()
{
    vec4 texCol = texture(uTex, chUV);
    vec3 normal = normalize(chNor);
    vec3 viewDirection = normalize(uViewPos - chFragPos);

    vec3 result = kA * uMaterial.kA * texCol.rgb;

    for (int i = 0; i < NUM_LIGHTS; i++)
    {
        vec3 lightDirection = normalize(uLights[i].pos - chFragPos);
        float dist = length(uLights[i].pos - chFragPos);
        float strength = 1.0 / (1.0 + uLights[i].falloff * dist * dist);

        float nD = max(dot(normal, lightDirection), 0.0);
        result += strength * uLights[i].kD * (nD * uMaterial.kD * texCol.rgb);

        vec3 reflectionDirection = reflect(-lightDirection, normal);
        float s = pow(max(dot(viewDirection, reflectionDirection), 0.0), uMaterial.shine);
        result += strength * uLights[i].kS * (s * uMaterial.kS);
    }

    outCol = vec4(result, texCol.a * uAlpha);
}