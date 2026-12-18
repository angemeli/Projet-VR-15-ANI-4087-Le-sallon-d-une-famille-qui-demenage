#include "piece/Meuble.h"

#include "NKFileSystem/NkFile.h"
#include "NKFileSystem/NkPath.h"
#include "NKLogger/NkLog.h"
#include "NKMath/NkFunctions.h"

using namespace nkentseu;

namespace vr15 {
    namespace {

        // Saute les espaces et les tabulations.
        void SauterBlancs(const char *&p) {
            while (*p == ' ' || *p == '\t') ++p;
        }

        // Lit un nombre décimal (le point et la virgule sont acceptés) et avance p juste après lui.
        // Écrit à la main : NkString n'a pas besoin d'être interrogé pour découper une ligne.
        bool LireNombre(const char *&p, float32 &valeur) {
            SauterBlancs(p);
            bool negatif = false;
            if (*p == '-') { negatif = true; ++p; }
            else if (*p == '+') ++p;
            if (*p < '0' || *p > '9') return false;
            float32 v = 0.f;
            while (*p >= '0' && *p <= '9') {
                v = v * 10.f + (float32)(*p - '0');
                ++p;
            }
            if (*p == '.' || *p == ',') {
                ++p;
                float32 echelle = 0.1f;
                while (*p >= '0' && *p <= '9') {
                    v += (float32)(*p - '0') * echelle;
                    echelle *= 0.1f;
                    ++p;
                }
            }
            SauterBlancs(p);
            valeur = negatif ? -v : v;
            return true;
        }

        // Attend un ';' et passe au champ suivant.
        bool Separateur(const char *&p) {
            if (*p != ';') return false;
            ++p;
            return true;
        }

    } // namespace

    // Rotation de +yaw autour de Y (même sens que NkQuatf(NkAngle, axe Y) utilisé par le déplacement).
    NkVec3f DuLocalAuMonde(float32 yaw, const NkVec3f &v) {
        const float32 c = math::NkCos(yaw), s = math::NkSin(yaw);
        return NkVec3f(c * v.x + s * v.z, v.y, -s * v.x + c * v.z);
    }

    // La rotation inverse : sert à exprimer un rayon dans le repère du meuble.
    NkVec3f DuMondeAuLocal(float32 yaw, const NkVec3f &v) {
        const float32 c = math::NkCos(yaw), s = math::NkSin(yaw);
        return NkVec3f(c * v.x - s * v.z, v.y, s * v.x + c * v.z);
    }

    bool ChargerMeubles(const char *relatif, NkVector<Meuble> &sortie) {
        // LocateResource cherche dans le dossier courant, à côté de l'exécutable puis dans leurs parents :
        // le programme se lance de n'importe où, et un paquet n'a qu'à livrer data/ à côté de l'exe.
        const NkString chemin = NkPath::LocateResource(relatif);
        if (chemin.Empty()) {
            logger.Errorf("[VR-15] fichier des meubles introuvable : %s\n", relatif);
            return false;
        }
        NkFile fichier(chemin.CStr(), NkFileMode::NK_READ);
        if (!fichier.IsOpen()) {
            logger.Errorf("[VR-15] impossible d'ouvrir %s\n", chemin.CStr());
            return false;
        }

        const NkVector<NkString> lignes = fichier.ReadLines();
        for (usize i = 0; i < lignes.Size(); ++i) {
            const char *p = lignes[i].CStr();
            SauterBlancs(p);
            if (*p == '\0' || *p == '#') continue; // ligne vide ou commentaire

            // Le nom, jusqu'au premier ';' (31 caractères au plus, espaces de fin retirés).
            Meuble m;
            int32 n = 0;
            while (*p != '\0' && *p != ';') {
                if (n < (int32)sizeof m.nom - 1) m.nom[n++] = *p;
                ++p;
            }
            while (n > 0 && m.nom[n - 1] == ' ') --n;
            m.nom[n] = '\0';

            // Puis six nombres : L (profondeur), l (largeur), h, x, z, rotation.
            float32 v[6] = {0.f, 0.f, 0.f, 0.f, 0.f, 0.f};
            bool ok = (n > 0) && Separateur(p);
            for (int32 k = 0; k < 6 && ok; ++k) {
                ok = LireNombre(p, v[k]);
                if (ok && k < 5) ok = Separateur(p);
            }
            if (!ok || v[0] < 1.f || v[1] < 1.f || v[2] < 1.f) {
                logger.Errorf("[VR-15] meubles.txt ligne %d ignoree (format nom;L;l;h;x;z;rotation)\n", (int)i + 1);
                continue;
            }

            m.profondeur = v[0] * 0.01f;   // cm -> m
            m.largeur = v[1] * 0.01f;
            m.hauteur = v[2] * 0.01f;
            m.centre = NkVec3f(v[3] * 0.01f, m.hauteur * 0.5f, v[4] * 0.01f);
            m.yaw = v[5] * 0.0174532925f;  // degrés -> radians
            sortie.PushBack(m);
        }
        logger.Infof("[VR-15] %d meubles charges depuis %s\n", (int)sortie.Size(), chemin.CStr());
        return true;
    }

} // namespace vr15
