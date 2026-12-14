#version 400 core
out vec4 FragColor;
in vec3 fPos; // world space
in vec3 fNor; //world space
in vec2 uv; //uv space
in mat3 TBN; //tangent space to world space
uniform float colorMult;
uniform vec4 uniformColor;
uniform float smoothness;
uniform bool useDiffuseMap;
uniform sampler2D diffuseMap;
uniform bool useNormalMap;
uniform sampler2D normalMap;
uniform vec3 cameraPos;

struct Light{
    vec4 color;
    vec3 position;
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
    vec4 result = vec4(0, 0, 0, 1);
    vec3 normal = normalize(fNor); //world space

    if (useNormalMap) {
        vec3 T_normal = texture(normalMap, uv).rgb;
        T_normal = T_normal * 2.0 - 1.0;
        normal = normalize(TBN *
                           //                       vec3(0,0,-1));
                           T_normal);//world space

//        normal = normalize(T_normal);//normal space

        //    normal = vec3(0.0, 0.0, 1.0);
    }

    vec4 baseColor = uniformColor;
    if (useDiffuseMap) {
        vec4 diffuse = texture(diffuseMap, uv);
        baseColor *= diffuse;
    }


    for (int i = 0; i < lightsAmount; i++) {
        if (lights[i].lightType == 0) {
            //d
            vec3 direction =  lights[i].position - fPos; //world space
//            vec3 direction =  fPos - lights[i].position; //world space
//            direction = TBN * direction; //normal space
            vec4 diffuseColor = max(dot(normalize(normal), normalize(direction)), 0) * lights[i].color * baseColor;
//            vec4 diffuseColor = max(dot(normalize(direction), normalize(normal)), 0) * lights[i].color * baseColor;
            //s
            vec3 reflectedRay = reflect(-normalize(direction), normalize(normal));
            vec3 view = normalize(cameraPos - fPos); //world space
//            vec3 view = normalize(fPos - cameraPos); //world space
//            view = TBN * view; //normal space

            // TODO: decouple smoothness (=power) from specular intensity (=effect strength)
            vec4 specularColor = pow(max(dot(reflectedRay, view), 0.0f), smoothness) * lights[i].color *  lights[i].specularIntensity;

            diffuseColor *= lights[i].lightIntensity;
            if (lights[i].lightIntensity <= 0) {
                specularColor *= lights[i].lightIntensity;
            }

            vec4 attenuation = (diffuseColor + specularColor) / (1 + 0.5 * length(direction) + 0.2 * pow(length(direction), 2));

            result += attenuation;
        }
        else if (lights[i].lightType == 1) {
            //d
            vec3 direction = normalize(lights[i].lightDirection); //world space
//            direction = direction * TBN; //normal space
            float diff = max(dot(normalize(normal), normalize(direction)), 0.0);
            vec4 diffuseColor = diff * lights[i].color * baseColor;

            //s
            vec4 specularColor = vec4(0.0);
            if (diff > 0.0) {
                vec3 reflectedRay = reflect(-normalize(direction), normalize(normal));
                vec3 view = normalize(cameraPos - fPos); //world space
//                view = view * TBN; //normal space
                float spec = pow(max(dot(view, reflectedRay), 0.0f), smoothness) * lights[i].specularIntensity;
                specularColor = spec * lights[i].color;
            }

            result += diffuseColor + specularColor;
        }
        else if (lights[i].lightType == 2){
            vec3 directionFromObject = lights[i].position - fPos; //direction from fragment to light //world space
            float degreesBetweenVectors = degrees(acos(dot(normalize(lights[i].lightDirection), normalize(directionFromObject))));

            if(degreesBetweenVectors <= lights[i].cutOffDegrees){
                //d
                vec3 direction = lights[i].position - fPos; //world space
//                direction = direction * TBN; //normal space

                vec4 diffuseColor = max(dot(normalize(normal), normalize(direction)), 0.0f) * lights[i].color * baseColor;
                //s
                vec3 reflectedRay = reflect(-normalize(direction), normalize(normal));
                vec3 view = normalize(cameraPos - fPos); //world space
//                view = view * TBN; //normal space
                vec4 specularColor = pow(max(dot(view, reflectedRay), 0.0f), smoothness) * lights[i].color * lights[i].specularIntensity;

                float epsilon = lights[i].innerCutOffDegrees - lights[i].cutOffDegrees;
                float intensity = clamp((degreesBetweenVectors - lights[i].cutOffDegrees) / epsilon, 0.0, 1.0);

                result += diffuseColor + specularColor;
            }
        }
    }
    result.a = 1;

    //a
    vec4 ambientColor = ambientIntensity * baseColor;
    ambientColor.a = 1.0f;

    FragColor = ambientColor + result;
}