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
out vec3 fTan;
out vec3 fBit;
out vec2 uv;
out mat3 TBN;

void main() {
  fPos = vec3(mMatrix * vec4(aPos, 1.0));  // world space
  fNor = vec3(mMatrix * vec4(aNor,0.0)); // world space
    fTan = vec3(mMatrix * vec4(aTan, 0));  // world space
    fBit = vec3(mMatrix * vec4(aBit, 0));  // world space
  uv = aUv;

    // from world to model???

    mat3 ObjectTBN = (mat3(
            vec4(aTan, 0.0),
            vec4(aBit, 0.0),
            vec4(aNor, 0.0)
    ));

    // TBN from world to Normal Space aTan aBit aNor
  TBN = (mat3(
          vec3(mMatrix * vec4(aTan, 0.0)),
          vec3(mMatrix * vec4(aBit, 0.0)),
          vec3(mMatrix * vec4(aNor, 0.0))
                  ));

    //transposed / inverse
    TBN = transpose(TBN);
//    TBN = transpose(ObjectTBN);

  gl_Position = mvpMatrix * vec4(aPos, 1.0); //aPos to camera space
}