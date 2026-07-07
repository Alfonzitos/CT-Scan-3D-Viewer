#version 430 core

in vec3 vObjPos;

out vec4 FragColor;

uniform sampler3D volumeTex;

uniform vec3 cameraPosObj;


uniform float stepSize;      
uniform float opacityScale;  
uniform float threshold;

uniform float xCutNeg; 
uniform float xCutPos; 
uniform float yCutNeg; 
uniform float yCutPos; 
uniform float zCutNeg; 
uniform float zCutPos;

uniform bool showBone;

// everything here is happening in cubes local space, 
// assuming cube is at [0,1]^3 and axis aligned 


bool intersectBox(vec3 rayOrigin, vec3 rayDir, out float tNear, out float tFar)
{

    // p(t) = Origin + t * ray
    // t = (p(t) - origin) / ray      :Components wise division of values in vector
    // 
    // doing this using vector means taking e.g 0 - 3, 0 - 5 and 0 - 1(xyz)
    // all at the same time. This gives t0s = how many times x, y and z respectively 
    // must be multiplied by t to reach that point.

    vec3 inverseRayDir = 1/rayDir;// division is expensive

    vec3 t0s = (vec3(0.0) - rayOrigin) * inverseRayDir; // gets what t needs to be for each x,y,z to intersect x,y,z = 0
    vec3 t1s = (vec3(1.0) - rayOrigin) * inverseRayDir; // gets what t needs to be for each x,y,z to intersect x,y,z = 1

    // depending on ray direction to box, we might intersect 0 or 1 plane first.
    // Selecting tsmaller as first hit(entry), and tbigger as second hit(exit) 
    vec3 tsmaller = min(t0s, t1s);
    vec3 tbigger  = max(t0s, t1s);

    // ray hasnt reched the box until all three "vector components(xyz)" are there,
    // which happens when the largest of t's them is reached
    tNear = max(max(tsmaller.x, tsmaller.y), tsmaller.z); // selecting the t that makes sure all are in the box

    // ray hasnt exited the box until all the vector is "out" 
    // which is when atleast one is outside of its slab
    tFar  = min(min(tbigger.x,  tbigger.y),  tbigger.z); // selecting the t that makes sure all have exited the box

    // checking so that the slabs overlap, and that if tNear is inside box intersection only works if tFar is greater 
    return tFar > max(tNear, 0.0);
}

// p(r) = Origin + t * ray.
// p(r) is a point in the coordinate system
void main()
{   

    vec3 rayOrigin = cameraPosObj; // where ray is originating from in local space

    vec3 rayDir    = normalize(vObjPos - cameraPosObj); // ray calculated between cameraPos in Obj space
                                                        // and where in local space the current fragment exists(i.e plane)


    float tNear, tFar; // where ray hits cube near and far
    if (!intersectBox(rayOrigin, rayDir, tNear, tFar))
        discard;


    float t = max(tNear, 0.0); // t(magnitude to start at) 
    float tEnd = tFar; // when to stop


    vec4 accum = vec4(0.0); //accumulate color and alpha

    for (; t < tEnd; t += stepSize)
    {
        vec3 pos = rayOrigin + t * rayDir;

        // ignore fragment if its outside of current rendering frame, added epsilon cuz 0.0 might render slice
        const float eps = 1e-5;

        if (pos.x < xCutNeg + eps || pos.x > xCutPos - eps ||
            pos.y < yCutNeg + eps || pos.y > yCutPos - eps ||
            pos.z < zCutNeg + eps || pos.z > zCutPos - eps)
        {
            continue;
        }

        
        float density = texture(volumeTex, pos).r; // gets density that is stored in R-channel
        

        float minHuns = -1024.0f;
        float maxHuns = 3071.0f;
        float rangeOfIntensity = maxHuns - minHuns;

        // remaps density values to 0,1 range and clamping outside values to 0 or 1
        float normalizedDensity = (density - minHuns) / rangeOfIntensity;
        if (normalizedDensity > 1.0f) normalizedDensity = 1.0f;
        if (normalizedDensity < 0.0f) normalizedDensity = 0.0f;
         

        // ignore adding air to accumulation
        if (normalizedDensity < threshold)
            continue;

        float w = normalizedDensity;

        // puts density as color in all three channels
        vec3 sampleColor = vec3(w);

        if (showBone == true && density > 100.0f && density < 3071.0f)
        {
            sampleColor = vec3(167, 199, 231) / 255;
            //sampleColor = vec3(255, 255, 255) / 255;
        }
   

        // higher density/color means less see through
        float sampleAlpha = w * opacityScale;


        if (density > 100.0f && density < 3071.0f)
        {
            sampleAlpha = 0.2;
        }




        // front-to-back alpha compositing 
            // later samples has less effect, where the sample depends on color and alpha
        accum.rgb += (1.0 - accum.a) * sampleColor * sampleAlpha;
            // later samples increases alpha by less(less effect)     
        accum.a += (1.0 - accum.a) * sampleAlpha;

        // stop before fully opaque, since later fragments have so little effect
        if (accum.a > 0.98)
            break;
    }

    // if ray passed through box, but just air, discard it
    if (accum.a <= 0.003)
        discard;

    FragColor = accum + 0.05f;

}





