#pragma once
#include <string>
#include <vector>

struct BodyPart { void* atomic; std::string bone; void* geometry; };

struct GeometryOps {
    virtual ~GeometryOps() = default;
    virtual void Set(void* atomic, void* geometry) = 0;
    virtual void AddRef(void* geometry) = 0;
    virtual void Release(void* geometry) = 0;
};

// Cambia las mallas del cuerpo por las de la armadura y recuerda las originales por hueso.
// Nunca guarda punteros a partes del cuerpo: el juego puede destruirlas y crear otras nuevas en la
// misma dirección (cambio de ropa, partida cargada, repetición). Retiene las mallas originales.
class ArmorSwap {
public:
    bool Worn(const std::vector<BodyPart>& body, const std::vector<BodyPart>& armor) const;
    int  Put(const std::vector<BodyPart>& body, const std::vector<BodyPart>& armor, GeometryOps& ops);
    void Take(const std::vector<BodyPart>& body, const std::vector<BodyPart>& armor, GeometryOps& ops);

private:
    struct Saved { std::string bone; void* geometry; };
    std::vector<Saved> saved_;
    void Forget(GeometryOps& ops);
};
