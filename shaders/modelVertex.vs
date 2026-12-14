#version 400
layout (location = 0) in vec3 aPos; //object space
layout (location = 1) in vec3 aNor; //object space
layout (location = 2) in vec2 aUv; //object space
layout (location = 3) in vec3 aTan; //object space
layout (location = 4) in vec3 aBit; //object space
uniform mat4 mvpMatrix;
uniform mat4 mMatrix;
out vec3 fPos;
out vec3 fNor;
out vec2 uv;
out mat3 TBN;

void main() {
    fPos = vec3(mMatrix * vec4(aPos, 1.0));  // world space
    uv = aUv;

//    fNor = vec3(mMatrix * vec4(aNor, 0.0)); // world space
//    // from world to model???
//
//    mat3 ObjectTBN = (mat3(
//    vec4(aTan, 0.0),
//    vec4(aBit, 0.0),
//    vec4(aNor, 0.0)
//    ));
//
//    // TBN from world to Normal Space aTan aBit aNor
//    TBN = (mat3(
//    vec3(mMatrix * vec4(aTan, 0.0)),
//    vec3(mMatrix * vec4(aBit, 0.0)),
//    vec3(mMatrix * vec4(aNor, 0.0))
//    ));

    //transposed / inverse
//    TBN = transpose(TBN);
    //    TBN = transpose(ObjectTBN);

    //testing
    vec3 T = normalize(vec3(mMatrix * vec4(aTan, 0.0)));
    vec3 B = normalize(vec3(mMatrix * vec4(aBit, 0.0)));
    vec3 N = normalize(vec3(mMatrix * vec4(aNor, 0.0)));

    fNor = N;
    TBN = mat3(T,B,N); //Tangent space to World space


    gl_Position = mvpMatrix * vec4(aPos, 1.0); //aPos to camera space
}