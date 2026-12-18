#include "tool.hpp"

namespace gimp {

const std::array<ToolInfo, 8>& GetTools() {
    static const std::array<ToolInfo, 8> tools = {{
        {ToolMode::Brush, "brush", "Pinceau", "P", ImGuiKey_P,
            "Peint avec la couleur courante sur le calque actif. "
            "En mode masque : rend la zone peinte visible.", true},
        {ToolMode::Highlighter, "highlighter", "Stabilo", "H", ImGuiKey_H,
            "Peint avec la couleur courante en parallelogramme : largeur double de la taille, hauteur egale a la taille. "
            "En mode masque : rend la zone peinte visible.", true},
        {ToolMode::Pencil, "pencil", "Crayon", "C", ImGuiKey_C,
            "Peint avec la couleur courante en laissant des pixels non peints (grain fixe, regle par le curseur Grain). "
            "En mode masque : rend la zone peinte visible.", true},
        {ToolMode::Eraser, "eraser", "Gomme", "Shift+E", ImGuiMod_Shift | ImGuiKey_E,
            "Efface les pixels du calque actif (transparence). "
            "En mode masque : cache la zone peinte.", true},
        {ToolMode::Bucket, "bucket", "Seau", "Shift+B", ImGuiMod_Shift | ImGuiKey_B,
            "Remplit avec la couleur courante la zone autour du clic dont la couleur est proche de celle du pixel clique, "
            "sur le calque actif (seuil regle par le curseur Tolerance). "
            "En mode masque : rend la zone visible.", false},
        {ToolMode::Shape, "ellipse", "Formes", "U", ImGuiKey_U,
            "Cliquez pour choisir une forme (ligne, rond, rectangle, triangle, pentagone, hexagone, fleche, etoile, coeur), puis maintenez le clic sur l'image : "
            "la forme s'agrandit jusqu'au relachement. Contour plein dont l'epaisseur suit la taille. "
            "En mode masque : rend le contour visible.", true},
        {ToolMode::Picker, "picker", "Pipette", "O", ImGuiKey_O,
            "Cliquez sur l'image pour reprendre sa couleur comme couleur de pinceau.", false},
        {ToolMode::Selection, "selection", "Selection rectangulaire", "R", ImGuiKey_R,
            "Glissez pour tracer un rectangle : le pinceau et la gomme n'agiront qu'a l'interieur. Glissez depuis l'interieur du rectangle pour deplacer ses pixels : la zone videe devient blanche sur le calque du bas, transparente sur les autres. Glissez une poignee pour l'agrandir ou la reduire. Une selection de moins de 5 x 5 px est retiree. Ctrl+A : tout selectionner.", false},
    }};
    return tools;
}

const ToolInfo& GetToolInfo(ToolMode mode) {
    for (const ToolInfo& tool : GetTools()) {
        if (tool.Mode == mode)
            return tool;
    }
    return GetTools()[0];
}

}
