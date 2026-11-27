#version 400 core
out vec4 FragColor;
in vec3 fPos;
in vec3 fNor;
in vec2 uv;
in mat3 TBN;
uniform float colorMult;
uniform vec4 uniformColor;
uniform sampler2D normalMap;

struct Light{
    vec4 color;
    vec3 position;
    float ambientIntensity;
    vec3 cameraPos;
    float specularIntensity;
    float lightIntensity;
};

uniform Light lights[20];
//uniform int lightsAmount;

void main()
{
    vec3 T_normal = texture(normalMap, uv).rgb;
    T_normal = normalize(T_normal * 2.0 - 1.0);

    //a
    vec4 ambientColor = lights[0].ambientIntensity * uniformColor;
    ambientColor.a = 1.0f;
    //d
    vec3 direction = fPos - lights[0].position;
//        direction = normalize(direction);
    vec3 normal = fNor;
//        normal = normalize(normal);
    vec4 diffuseColor = max(dot(normalize(direction), -normal), 0.0f) * lights[0].color * uniformColor * lights[0].lightIntensity;
    //s
    vec3 reflectedRay = reflect(-normalize(direction), normal);
    vec3 view = normalize(fPos - lights[0].cameraPos);
    vec4 sCol = vec4(1,1,1,1);
//    vec4 specularColor = pow(max(dot(reflectedRay, view), 0.0f), lights[0].specularIntensity) * lights[0].color * uniformColor;
    vec4 specularColor = pow(max(dot(reflectedRay, view), 0.0f), lights[0].specularIntensity) * lights[0].color;

    vec4 attenuation = (diffuseColor + specularColor) / (1 + 0.5 * length(-direction) + 0.2 * pow(length(-direction),2));

    FragColor = ambientColor + attenuation;
//    FragColor = lights[0].color;
//    FragColor = lights[0].position;
//    FragColor = ambientColor;
//    FragColor = diffuseColor;
//    FragColor = uniformColor + specularColor;

//   FragColor = vec4(fNor.x, fNor.y, fNor.z, 1);
//   FragColor = uniformColor;
//   FragColor = vec4(fNor.x, fNor.y, fNor.z, 1) + uniformColor;
//   FragColor = vec4(fPos.x, fPos.y, fPos.z, 1);
//   FragColor = texture(, uv);


//   FragColor = vec4(fNor.x, fNor.y, fNor.z, 1) * colorMult;
//FragColor = vec4(fNor.x, fNor.y, fNor.z, 1) * uniformColor;
}