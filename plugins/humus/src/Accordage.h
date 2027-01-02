// La basse et la batterie de chaque preset, rapprochees des morceaux de reference de leur style (NOTES.md, « Le top 200 »).
// Ces valeurs remplacent celles de Sons.h et SonsVoix.h. Ecrit par outils/poser_accords.py : ne pas modifier a la main.
#pragma once

namespace humus::detail
{
struct AccordBasse { const char* preset; float coupure, resonance, balayage, duree, saturation, grave; };
constexpr AccordBasse accordsBasse[] = {
    { "acidcore", 93.0f, 0.75f, 0.576f, 0.413f, 0.75f, 0.36f },
    { "ambient", 179.0f, 0.001f, 0.414f, 0.615f, 0.697f, 1.0f },
    { "chillgressive", 371.0f, 0.152f, 0.097f, 0.688f, 0.524f, 0.0f },
    { "cloud", 555.0f, 0.405f, 0.238f, 0.517f, 0.086f, 0.999f },
    { "dark-psy", 165.0f, 0.066f, 0.246f, 0.665f, 0.38f, 0.043f },
    { "deep-house", 91.0f, 0.0f, 0.149f, 0.654f, 0.7f, 0.921f },
    { "disco", 187.0f, 0.209f, 0.251f, 0.205f, 0.136f, 0.035f },
    { "drum-and-bass", 91.0f, 0.397f, 0.001f, 0.597f, 0.064f, 0.58f },
    { "dub-techno", 381.0f, 0.03f, 0.291f, 0.453f, 0.696f, 0.063f },
    { "forest", 255.0f, 0.204f, 0.188f, 0.647f, 0.42f, 0.009f },
    { "full-on", 92.0f, 0.664f, 0.53f, 0.401f, 0.559f, 0.041f },
    { "goa", 91.0f, 0.75f, 0.653f, 0.401f, 0.285f, 0.085f },
    { "hip-hop", 414.0f, 0.328f, 0.335f, 0.241f, 0.062f, 0.093f },
    { "hitech", 577.0f, 0.137f, 0.186f, 0.673f, 0.319f, 0.059f },
    { "house", 1260.0f, 0.206f, 0.531f, 0.216f, 0.061f, 0.638f },
    { "lofi", 697.0f, 0.004f, 0.145f, 0.201f, 0.7f, 0.657f },
    { "mentalcore", 91.0f, 0.616f, 0.483f, 0.461f, 0.78f, 0.041f },
    { "post-rock", 114.0f, 0.193f, 0.392f, 0.697f, 0.078f, 0.25f },
    { "psy-groovy", 92.0f, 0.6f, 0.196f, 0.57f, 0.437f, 0.067f },
    { "psy-progressive", 102.0f, 0.476f, 0.533f, 0.518f, 0.206f, 0.036f },
    { "psybient", 588.0f, 0.05f, 0.066f, 0.48f, 0.7f, 0.99f },
    { "psychill", 275.0f, 0.237f, 0.444f, 0.587f, 0.27f, 0.27f },
    { "psytrance", 91.0f, 0.512f, 0.554f, 0.409f, 0.387f, 0.024f },
    { "reggae", 138.0f, 0.75f, 0.432f, 0.226f, 0.483f, 0.095f },
    { "rock-psyche", 91.0f, 0.157f, 0.002f, 0.415f, 0.72f, 0.023f },
    { "ska", 169.0f, 0.745f, 0.019f, 0.277f, 0.045f, 0.229f },
    { "soul-funk", 95.0f, 0.75f, 0.505f, 0.513f, 0.238f, 0.069f },
    { "techno", 91.0f, 0.372f, 0.193f, 0.484f, 0.688f, 0.1f },
    { "tribe", 498.0f, 0.428f, 0.565f, 0.221f, 0.662f, 0.087f },
    { "trip-hop", 408.0f, 0.202f, 0.219f, 0.475f, 0.584f, 0.089f } };

// Le kit : saturation, puis hauteur du kick (demi-tons), couleur et niveau (dB) du kick et de la caisse, niveau du clap, couleur et niveau des charleys.
struct AccordBatterie { const char* preset; float saturation, kickHauteur, kickCouleur, kick, caisseCouleur, caisse, clap, charleysCouleur, charleys; };
constexpr AccordBatterie accordsBatterie[] = {
    { "acidcore", 0.455f, 0.0f, 0.695f, -1.1f, 0.478f, 1.6f, 1.4f, 0.724f, 0.7f },
    { "ambient", 0.007f, 3.3f, 0.499f, 1.8f, 0.607f, -5.0f, 1.0f, 0.458f, -0.4f },
    { "chillgressive", 0.18f, -0.7f, 0.768f, -2.4f, 0.479f, -2.4f, 5.0f, 0.616f, 5.2f },
    { "cloud", 0.097f, 5.5f, 0.85f, 1.5f, 0.341f, -0.5f, 2.0f, 0.641f, -2.4f },
    { "dark-psy", 0.024f, -1.7f, 0.434f, 1.3f, 0.558f, -3.2f, -1.5f, 0.409f, 2.6f },
    { "deep-house", 0.031f, -1.2f, 0.495f, 2.4f, 0.507f, -4.8f, 0.7f, 0.52f, 2.1f },
    { "disco", 0.021f, 3.9f, 0.471f, -0.6f, 0.558f, -2.6f, -0.1f, 0.561f, 3.2f },
    { "drum-and-bass", 0.0f, -0.1f, 0.686f, -1.2f, 0.735f, -6.0f, 5.9f, 0.653f, 6.0f },
    { "forest", 0.131f, -2.3f, 0.356f, 0.1f, 0.472f, -4.8f, -0.5f, 0.51f, -2.1f },
    { "full-on", 0.004f, -1.7f, 0.449f, 0.0f, 0.604f, -4.7f, -1.3f, 0.667f, 3.0f },
    { "goa", 0.0f, 0.8f, 0.217f, -1.6f, 0.497f, -0.4f, 1.0f, 0.444f, 4.3f },
    { "hitech", 0.318f, -3.4f, 0.4f, -1.9f, 0.511f, -3.1f, 1.5f, 0.511f, 3.4f },
    { "house", 0.038f, 0.7f, 0.645f, -2.1f, 0.353f, -0.4f, -1.1f, 0.229f, 2.9f },
    { "lofi", 0.013f, 3.4f, 0.525f, -1.3f, 0.672f, -5.3f, 3.7f, 0.773f, 3.8f },
    { "mentalcore", 0.416f, 0.0f, 0.807f, 0.8f, 0.504f, 0.6f, -2.4f, 0.486f, -2.4f },
    { "post-rock", 0.012f, 3.4f, 0.676f, -0.8f, 0.271f, -1.0f, -0.2f, 0.499f, 2.0f },
    { "psy-groovy", 0.035f, -0.3f, 0.532f, -0.6f, 0.492f, -2.3f, -0.7f, 0.612f, 2.0f },
    { "psy-progressive", 0.009f, 0.6f, 0.593f, 0.5f, 0.588f, -3.9f, 0.7f, 0.627f, 1.0f },
    { "psybient", 0.0f, 2.1f, 0.449f, 2.6f, 0.687f, -4.5f, 0.6f, 0.449f, -0.5f },
    { "psychill", 0.06f, -0.5f, 0.55f, -0.8f, 0.503f, -1.7f, -0.5f, 0.337f, 1.4f },
    { "psytrance", 0.03f, -1.7f, 0.342f, -0.3f, 0.624f, -5.9f, 1.8f, 0.595f, 1.2f },
    { "reggae", 0.148f, 6.3f, 0.728f, -2.2f, 0.568f, -1.9f, -0.1f, 0.417f, 3.9f },
    { "rock-psyche", 0.008f, 1.1f, 0.518f, -0.9f, 0.575f, -5.4f, 1.1f, 0.517f, 3.9f },
    { "ska", 0.001f, 3.0f, 0.531f, -2.2f, 0.223f, -5.6f, 1.3f, 0.499f, 3.0f },
    { "soul-funk", 0.005f, 0.6f, 0.5f, 0.6f, 0.537f, -1.6f, -0.6f, 0.563f, 2.2f },
    { "synthwave", 0.008f, 3.0f, 0.299f, -1.0f, 0.538f, -2.8f, -1.8f, 0.214f, 3.9f },
    { "techno", 0.207f, -1.2f, 0.812f, -2.5f, 0.69f, -5.5f, 3.1f, 0.338f, 5.9f },
    { "techno-roulante", 0.234f, -1.6f, 0.503f, -2.6f, 0.553f, 0.5f, -0.4f, 0.613f, 5.3f },
    { "tribe", 0.331f, 0.0f, 0.513f, -0.6f, 0.483f, -0.5f, 0.1f, 0.381f, 1.9f },
    { "trip-hop", 0.043f, 4.7f, 0.444f, -0.3f, 0.564f, -0.2f, 0.9f, 0.475f, 0.7f } };
} // namespace humus::detail
