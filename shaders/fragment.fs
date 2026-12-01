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
    vec3 cameraPos;
    float specularIntensity;
    float lightIntensity;
    int lightType;
    vec3 lightDirection;
    float cutOffDegrees;
    float innerCutOffDegrees;
};

uniform Light lights[20];
uniform int lightsAmount;
uniform float ambientIntensity;

void main()
{
    vec4 result = vec4(0,0,0,1);
    vec3 normal = fNor;
    //map from [-1,1] to [0,1]
//    vec3 rgb_normal = normal * 0.5 + 0.5;

    vec3 T_normal = texture(normalMap, uv).rgb;
    T_normal = T_normal * 2.0 - 1.0;
    normal = normalize(TBN * T_normal);


    for (int i = 0; i < lightsAmount; i++) {
        if (lights[i].lightType == 0) {
            //d
            vec3 direction = TBN * (fPos - lights[i].position);
            vec4 diffuseColor = max(dot(normalize(direction), -normal), 0.0f) * lights[i].color * uniformColor;
            //s
            vec3 reflectedRay = reflect(-normalize(direction), normal);
            vec3 view = TBN * normalize(fPos - lights[i].cameraPos);
            //    vec4 specularColor = pow(max(dot(reflectedRay, view), 0.0f), lights[0].specularIntensity) * lights[0].color * uniformColor;
            vec4 specularColor = pow(max(dot(reflectedRay, view), 0.0f), lights[i].specularIntensity) * lights[i].color;

            diffuseColor *= lights[i].lightIntensity;
            if (lights[i].lightIntensity <= 0) {
                specularColor *= lights[i].lightIntensity;
            }

            vec4 attenuation = (diffuseColor + specularColor) / (1 + 0.5 * length(-direction) + 0.2 * pow(length(-direction), 2));

            result += attenuation;
        }
        else if (lights[i].lightType == 1) {
            //d
            vec3 direction = TBN * (-normalize(lights[i].lightDirection));
            vec4 diffuseColor = max(dot(normalize(direction), -normal), 0.0f) * lights[i].color * uniformColor;
            //s
            vec3 reflectedRay = reflect(-normalize(direction), normal);
            vec3 view = TBN * normalize(fPos - lights[i].cameraPos);
            //    vec4 specularColor = pow(max(dot(reflectedRay, view), 0.0f), lights[0].specularIntensity) * lights[0].color * uniformColor;
            vec4 specularColor = pow(max(dot(reflectedRay, view), 0.0f), lights[i].specularIntensity) * lights[i].color;

            diffuseColor *= lights[i].lightIntensity;
//            specularColor *= lights[i].lightIntensity;

            result += diffuseColor + specularColor;
        }
        else if (lights[i].lightType == 2){
            vec3 directionToObject = TBN * (fPos - lights[i].position); //direction from light to fragment
            float degreesBetweenVectors = degrees(acos(dot(normalize(lights[i].lightDirection), -normalize(directionToObject))));

            if(degreesBetweenVectors <= lights[i].cutOffDegrees){
                //d
                vec3 direction = TBN * (fPos - lights[i].position);
                vec4 diffuseColor = max(dot(normalize(direction), -normal), 0.0f) * lights[i].color * uniformColor;
                //s
                vec3 reflectedRay = reflect(-normalize(direction), normal);
                vec3 view = TBN * normalize(fPos - lights[i].cameraPos);
                //    vec4 specularColor = pow(max(dot(reflectedRay, view), 0.0f), lights[0].specularIntensity) * lights[0].color * uniformColor;
                vec4 specularColor = pow(max(dot(reflectedRay, view), 0.0f), lights[i].specularIntensity) * lights[i].color;

                float epsilon = lights[i].innerCutOffDegrees - lights[i].cutOffDegrees;
                float intensity = clamp((degreesBetweenVectors - lights[i].cutOffDegrees) / epsilon, 0.0, 1.0);

                diffuseColor *= intensity * lights[i].lightIntensity;
//                specularColor *= intensity * lights[i].lightIntensity;

                result += diffuseColor + specularColor;
            }
        }
    }
    result.a = 1;

    //a
    vec4 ambientColor = ambientIntensity * uniformColor;
    ambientColor.a = 1.0f;

    FragColor = ambientColor + result;
}