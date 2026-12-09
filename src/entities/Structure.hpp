#pragma once
#include <raylib.h>

// Tipos de estructura que el jugador puede colocar en su turno (issue #74).
enum class StructureType
{
    Floor,   // Suelo: plataforma horizontal sobre la que se puede andar
    Wall,    // Pared: bloque vertical que sirve de cobertura
    Stairs,  // Escalera: triángulo rectángulo para subir a sitios altos
    Count
};

class Structure
{
    public:
        // center: centro de la estructura. flipped: espejo horizontal
        // (la escalera sube hacia la izquierda sin espejo y hacia la derecha con él).
        Structure(StructureType type, Vector2 center, bool flipped = false);

        // Datos de cada tipo (tamaño en unidades de juego, sprite y nombre para la UI).
        static Vector2 GetSize(StructureType type);
        static const char* GetTexturePath(StructureType type);
        static const char* GetName(StructureType type);
        static Rectangle GetBoundsAt(StructureType type, Vector2 center);

        // Altura (Y) de la parte de arriba en la columna x (se recorta a la estructura).
        // Suelo y pared son planos; la escalera es una rampa.
        float GetSurfaceYAt(float x) const;
        // Punto más alto de la superficie entre minX y maxX.
        float GetTopYOver(float minX, float maxX) const;
        // Choque con un rectángulo respetando la forma (triángulo en la escalera).
        bool CollidesWith(Rectangle rect) const;

        // Distancia de un punto a la estructura (0 si está dentro de su rectángulo).
        float DistanceTo(Vector2 point) const;

        void ApplyDamage(float amount);
        // Color para dibujarla más oscura cuanto más dañada está.
        Color GetDamageTint() const;

        // tint permite dibujarla semitransparente o coloreada (p. ej. de fantasma).
        void Render(Color tint = WHITE) const;
        // Igual que Render pero escalada respecto a su centro (p. ej. en el menú).
        void RenderScaled(float scale, Color tint = WHITE) const;

        StructureType GetType() const { return type; }
        Vector2 GetCenter() const { return center; }
        Rectangle GetBounds() const { return GetBoundsAt(type, center); }
        bool IsFlipped() const { return flipped; }
        float GetHp() const { return hp; }
        bool IsDestroyed() const { return hp <= 0.0f; }

    private:
        void RenderInto(Rectangle destination, Color tint) const;

        StructureType type;
        Vector2 center;
        bool flipped;
        float hp;
};
