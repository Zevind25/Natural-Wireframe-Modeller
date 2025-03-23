#include "Wireframe.h"

//TODO: have to worry about frenet frame twisting shit when calculating all point info for wires
//implement the alg he taught in class
//add global wire thickness param
    //eventually add per wire thickness param

//will go through the half edge data struct and use all edges to make wires
//the geometry will be a little cooked in the intersections i think
    //not sure how to fix it off the top rn tho
    //do edge detection with the edges created by the wires and place all new point such that they dont overlap, but intersect
        //could also do some funky shit with making all corners of wires connect

//only need to make points at both vertexes as they are straight lines
//can then connect them with quads or triangles, whichever i can figure out
void ConvertModelToWireframe(ModelInfo* model) {

    
}

//will go through the half edge data struct and pick points that are along a chain of edges
//with a random number of points (within a range) for each curve to make wireframe
    //between some parameters either i choose, or expose to the user
//once again the geometry at intersections will be a little cooked

//will have to have more regular points along the curve to make it look nice
    //user defined smoothness -> already have vars for it
    //i think it will be best to draw the points along the curve in "straight lines" rather than "circles"
        //im thinking about rendering geometry but i dont actually know what will be best
            //maybe draw it in quads???? cause i somehow need to define faces for the eventual export .obj
void ConvertModelToNaturalWireframe(float wireIncrement) {


}


//randomizes the wireframe model
void RandomizeWireframe(bool isNaturalWireframe, float wireIncrement) {

    //TODO: very easy to add undo states to this. simply record the current wireframe in a list before regenerating

    if (isNaturalWireframe) {

        //just call the function again and because of the randomness, it will auto make it new
        ConvertModelToNaturalWireframe(wireIncrement);
    }else {

        //this will store the original wireframe and simply go through random edges and delete their associated wires
            //will store the original bc every time its clicked, the regenerated will be overwritten
    }

}