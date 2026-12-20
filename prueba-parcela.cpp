// g++ -std=c++20 prueba-parcela.cpp -o parcela
// Una parcela cruza regiones negativas. El corredor de entrada debe seguir libre.
#include "Build.hpp"
#include <iostream>
using namespace vado;
#define VERIFY(x) do { if(!(x)){ std::cerr<<"Error en linea "<<__LINE__<<"\n";return 1;} }while(false)
int main(){
    for(int giro=0;giro<4;giro++){
        World mundo(998);
        std::vector<Part> frente;
        for(int x=-4;x<=4;x++)for(int y=0;y<4;y++){
            if(x>=-1 && x<=1 && y<3)continue;
            frente.push_back({{x,y,0},Wood});
        }
        // El módulo vigente solo acepta apoyo inferior. El dintel queda pendiente.
        Plan muros=place(frente,{0,1,-16},giro);
        VERIFY(mundo.preview(muros)==Result::Unsupported);
        VERIFY(mundo.changes()==0);
        Plan laterales;
        for(const auto& e:muros)if(e.p[1]<4)laterales.push_back(e);
        VERIFY(mundo.commit(laterales)==Result::Ok);
        VERIFY(mundo.takeDirty().size()>=2);
        VERIFY(mundo.at({0,1,-16})==Air);
        World copia(998);
        VERIFY(copia.load(mundo.save()));
        VERIFY(copia.save()==mundo.save());
        VERIFY(copia.commit(laterales)==Result::Conflict);
        Plan desmontar;
        for(const auto& e:laterales)desmontar.push_back({e.p,e.after,e.before});
        VERIFY(copia.commit(desmontar)==Result::Ok);
        VERIFY(copia.save()==World(998).save());
    }
    std::cout<<"Parcela OK: cuatro orientaciones, acceso, recarga y desmontaje\n";
}
