// DiccionarioTraductorCompleto.cpp
#include <windows.h>
#include <iostream>
#include <map>
#include <string>
#include <fstream>
#include <sstream>
#include <iomanip>
#include <vector>
#include <algorithm>
#include <cctype>
#include <stack>

using namespace std;

struct Palabra {
    int id;
    string ing;
    string esp;
    string desc;
};

// ---------- Utilidades de consola ----------
int obtenerAnchoConsola() {
    CONSOLE_SCREEN_BUFFER_INFO csbi;
    int ancho = 80;
    if (GetConsoleScreenBufferInfo(GetStdHandle(STD_OUTPUT_HANDLE), &csbi)) {
        ancho = csbi.srWindow.Right - csbi.srWindow.Left + 1;
        if (ancho < 40) ancho = 40;
    }
    return ancho;
}

void limpiarConsola() { system("cls"); }
void esperarMenu() { cout << "\nPresione enter para continuar..."; cin.get(); }
void imprimirLineaSuperior(int ancho) { cout << "o" << string(ancho - 2, '-') << "o" << endl; }
void imprimirLineaInferior(int ancho) { cout << "o" << string(ancho - 2, '-') << "o" << endl; }
void imprimirLineaVacia(int ancho) { cout << "°" << string(ancho - 2, ' ') << "°" << endl; }
void imprimirEnMarco(const string &texto) {
    int ancho = obtenerAnchoConsola();
    int espacioInterno = ancho - 4;
    int espaciosIzq = max(0, (espacioInterno - (int)texto.length()) / 2);
    int espaciosDer = max(0, espacioInterno - (espaciosIzq + (int)texto.length()));
    cout << "° " << string(espaciosIzq, ' ') << texto << string(espaciosDer, ' ') << " °" << endl;
}
void mostrarTitulo(const string &titulo) {
    int ancho = obtenerAnchoConsola();
    limpiarConsola();
    imprimirLineaSuperior(ancho);
    imprimirLineaVacia(ancho);
    imprimirEnMarco(titulo);
    imprimirLineaVacia(ancho);
    imprimirLineaInferior(ancho);
    cout << endl;
}

// ---------- Manejo de archivo ----------
int cargarDiccionario(map<int, Palabra> &diccionario) {
    ifstream archivo("diccionario.txt");
    string linea;
    int ultimoID = 0;
    if (archivo.is_open()) {
        while (getline(archivo, linea)) {
            if (linea.empty()) continue;
            stringstream ss(linea);
            string idStr, ing, esp, desc;
            getline(ss, idStr, '|'); getline(ss, ing, '|'); getline(ss, esp, '|'); getline(ss, desc, '|');
            if (!idStr.empty() && !ing.empty() && !esp.empty()) {
                int id = stoi(idStr);
                diccionario[id] = {id, ing, esp, desc};
                if (id > ultimoID) ultimoID = id;
            }
        }
        archivo.close();
    }
    return ultimoID;
}

// Reacomoda IDs consecutivos tras eliminar
void reacomodarIDs(map<int, Palabra> &diccionario) {
    map<int, Palabra> temp;
    int nuevoID = 1;
    for (auto &kv : diccionario) {
        Palabra p = kv.second;
        p.id = nuevoID;
        temp[nuevoID] = p;
        nuevoID++;
    }
    diccionario = temp;
}

void guardarDiccionario(const map<int, Palabra> &diccionario) {
    ofstream archivo("diccionario.txt", ios::trunc);
    if (archivo.is_open()) {
        for (auto &kv : diccionario) {
            const Palabra &p = kv.second;
            archivo << p.id << "|" << p.ing << "|" << p.esp << "|" << p.desc << "\n";
        }
        archivo.close();
    }
}

// ---------- Helpers de texto ----------
string toLowerStr(const string &s) {
    string out = s;
    transform(out.begin(), out.end(), out.begin(), [](unsigned char c){ return tolower(c); });
    return out;
}

bool esFuncion(const string &linea) {
    size_t posA = linea.find('(');
    size_t posC = linea.find(')');
    if (posA == string::npos || posC == string::npos || posC < posA) return false;
    size_t posP = linea.find(';');
    if (posP != string::npos && posP < posC) return false;
    string t = linea;
    while (!t.empty() && isspace((unsigned char)t.back())) t.pop_back();
    if (!t.empty() && t.back() == ';') return false;
    return true;
}

string traducirPorDiccionarioLine(const string &lineaOrig, const map<int, Palabra> &diccionario) {
    static map<string, string> cache;
    static int cacheSize = 0;
    if (cacheSize != (int)diccionario.size()) {
        cache.clear();
        for (auto &kv : diccionario) {
            string key = toLowerStr(kv.second.ing);
            cache[key] = kv.second.esp;
        }
        cacheSize = (int)diccionario.size();
    }
    string res, token;
    auto flushToken = [&]() {
        if (token.empty()) return;
        string tokenLow = toLowerStr(token);
        auto it = cache.find(tokenLow);
        if (it != cache.end()) {
            string reemplazo = it->second;
            if (!token.empty() && isupper((unsigned char)token[0])) reemplazo[0] = toupper((unsigned char)reemplazo[0]);
            res += reemplazo;
        } else res += token;
        token.clear();
    };
    for (char c : lineaOrig) {
        if (isalnum((unsigned char)c) || c == '_') token.push_back(c);
        else { flushToken(); res.push_back(c); }
    }
    flushToken();
    return res;
}

// ---------- Traductor de código ----------
void traducirCodigoUsandoDiccionario(const map<int, Palabra> &diccionario) {
    mostrarTitulo("TRADUCTOR DE INGLES ESPANIOL");
    cout << "Ingrese su codigo linea a linea...\n\n";
    cout << "Al finalizar digite fin o traducir para terminar_\n\n";
    vector<string> codigo;
    string linea;
    int num = 1;
    while (true) {
        cout << num << "> ";
        getline(cin, linea);
        if (linea == "fin" || linea == "traducir") break;
        codigo.push_back(linea); num++;
    }

    vector<string> salida; salida.reserve(codigo.size()+10);
    stack<string> estructuraStack;

    for (size_t i=0;i<codigo.size();i++) {
        string l = codigo[i];
        string ltrim = l; ltrim.erase(ltrim.begin(), find_if(ltrim.begin(), ltrim.end(), [](unsigned char ch){ return !isspace(ch); }));
        bool tieneA = l.find('{')!=string::npos, tieneC = l.find('}')!=string::npos;
        bool lineaEsFuncion = esFuncion(l);

        string processed = traducirPorDiccionarioLine(l, diccionario);

        if (tieneA) {
            string out; size_t last=0,pos;
            while ((pos=processed.find('{',last))!=string::npos) {
                out += processed.substr(last,pos-last);
                if (lineaEsFuncion) { estructuraStack.push("func"); out += "{"; }
                else { estructuraStack.push("control"); out += "llave_inicio"; }
                last = pos+1;
            }
            out += processed.substr(last);
            processed = out;
        }
        if (tieneC) {
            string out; size_t last=0,pos;
            while ((pos=processed.find('}',last))!=string::npos) {
                out += processed.substr(last,pos-last);
                if (!estructuraStack.empty()) {
                    string top=estructuraStack.top(); estructuraStack.pop();
                    if (top=="func") out+="}";
                    else out+="llave_fin";
                } else out+="}";
                last=pos+1;
            }
            out += processed.substr(last);
            processed = out;
        }

        salida.push_back(processed);
    }

    ofstream fout("traduccion.txt", ios::trunc);
    cout << "\n" << string(obtenerAnchoConsola(),'=') << "\n";
    cout << "  CODIGO TRADUCIDO DE INGLES A ESPANIOL \n";
    cout << string(obtenerAnchoConsola(),'=') << "\n\n";
    for (auto &ln:salida){ cout<<ln<<"\n"; if(fout.is_open()) fout<<ln<<"\n"; }
    if(fout.is_open()) fout.close();
    cout<<"\nTraduccion guardada en 'traduccion.txt'.\n";
}

// ---------- Mostrar lista ----------
void mostrarLista(const map<int, Palabra> &diccionario) {
    mostrarTitulo("LISTA COMPLETA DEL DICCIONARIO");
    if(diccionario.empty()){ cout<<"El diccionario esta vacio.\n"; return; }
    int ancho = obtenerAnchoConsola();
    int anchoID=5, anchoIng=20, anchoEsp=40;
    
    cout<<left<<setw(anchoID)<<"ID"<<setw(anchoIng)<<"Ingles"<<setw(anchoEsp)<<"Espaniol"<<"Descripcion\n";
    cout << string(ancho,'.') << endl;
	//cout<<string(50,'-')<<endl;
    for(auto &kv:diccionario){
        const Palabra &p=kv.second;
        cout<<left<<setw(anchoID)<<p.id<<setw(anchoIng)<<p.ing<<setw(anchoEsp)<<p.esp<<p.desc<<endl;
    }
}

// ---------- MAIN ----------
int main() {
    //SetConsoleOutputCP(65001);
    //SetConsoleCP(65001);
    SetConsoleOutputCP(850);

    map<int, Palabra> diccionario;
    int ultimoID = cargarDiccionario(diccionario);

    int opcion=-1;
    do {
        limpiarConsola();
        int ancho = obtenerAnchoConsola();
        imprimirLineaSuperior(ancho);
        imprimirLineaVacia(ancho);
        imprimirEnMarco("===== MENU DICCIONARIO =====");
        imprimirLineaVacia(ancho);
        imprimirEnMarco("1. Agregar nueva palabra");
        imprimirEnMarco("2. Eliminar palabra");
        imprimirEnMarco("3. Buscar palabra");
        imprimirEnMarco("4. Actualizar palabra");
        imprimirEnMarco("5. Mostrar lista completa");
        imprimirEnMarco("6. Traducir texto ");
        imprimirEnMarco("0. Salir");
        imprimirLineaVacia(ancho);
        imprimirLineaInferior(ancho);

        cout<<"\nElige una opcion: ";
        if(!(cin>>opcion)){ cin.clear(); string skip; getline(cin,skip); opcion=-1; }
        cin.ignore();

        switch(opcion){
            case 1:{ // Agregar
                char repetir='s';
                while(repetir=='s'||repetir=='S'){
                    mostrarTitulo("AGREGAR NUEVA PALABRA");
                    string ing,esp,desc;
                    cout<<"Ingrese palabra en ingles: "; getline(cin,ing);
                    cout<<"Ingrese traduccion al espaniol: "; getline(cin,esp);
                    cout<<"Ingrese descripcion (opcional): "; getline(cin,desc);
                    ultimoID++; diccionario[ultimoID]={ultimoID,ing,esp,desc};
                    guardarDiccionario(diccionario);
                    cout<<"\n? Palabra agregada con ID "<<ultimoID<<".\n";
                    cout<<"\nDesea agregar otra palabra? (s/n): "; cin>>repetir; cin.ignore();
                }
                break;
            }
            case 2:{ // Eliminar
                char repetir='s';
                while(repetir=='s'||repetir=='S'){
                    mostrarTitulo("ELIMINAR PALABRA");
                    cout<<"Ingrese ID o palabra en ingles a eliminar: ";
                    string entrada; getline(cin,entrada);
                    bool encontrado=false;
                    if(!entrada.empty()&&isdigit((unsigned char)entrada[0])){
                        int id=stoi(entrada);
                        if(diccionario.erase(id)) encontrado=true;
                    }else{
                        for(auto it=diccionario.begin();it!=diccionario.end();){
                            if(it->second.ing==entrada){ it=diccionario.erase(it); encontrado=true; } else ++it;
                        }
				}
                    if(encontrado){ reacomodarIDs(diccionario); guardarDiccionario(diccionario); 
					
					if (!diccionario.empty()) {
        			ultimoID = diccionario.rbegin()->first;
					
					}else { ultimoID = 0;
       				}
					
					cout<<"\n???  Eliminado correctamente.\n"; 
					}else cout<<"\n??  No se encontro el registro.\n";
                    	cout<<"\nDesea eliminar otra palabra? (s/n): "; cin>>repetir; cin.ignore();
				}            
                break;
            }
			        case 3:{ // Buscar
                char repetir='s';
                while(repetir=='s'||repetir=='S'){
                    mostrarTitulo("BUSCAR PALABRA");
                    cout<<"Ingrese ID o palabra en ingles a buscar: ";
                    string entrada; getline(cin,entrada);
                    bool encontrado=false;
                    if(!entrada.empty()&&isdigit((unsigned char)entrada[0])){
                        int id=stoi(entrada);
                        auto it=diccionario.find(id);
                        if(it!=diccionario.end()){ const Palabra &p=it->second; cout<<"\nID:"<<p.id<<" | "<<p.ing<<" = "<<p.esp<<"\nDescripcion: "<<p.desc<<endl; encontrado=true; }
                    }else{
                        for(auto &kv:diccionario){ const Palabra &p=kv.second; if(p.ing==entrada){ cout<<"\nID:"<<p.id<<" | "<<p.ing<<" = "<<p.esp<<"\nDescripcion: "<<p.desc<<endl; encontrado=true; } }
                    }
                    if(!encontrado) cout<<"\n??  No se encontro el registro.\n";
                    cout<<"\nDesea buscar otra palabra? (s/n): "; cin>>repetir; cin.ignore();
                }
                break;
            }
            case 4:{ // Actualizar
                char repetir='s';
                while(repetir=='s'||repetir=='S'){
                    mostrarTitulo("ACTUALIZAR PALABRA");
                    cout<<"Ingrese ID o palabra en ingles a actualizar: ";
                    string entrada; getline(cin,entrada);
                    bool encontrado=false;
                    for(auto &kv:diccionario){ Palabra &p=kv.second;
                        if(to_string(p.id)==entrada || p.ing==entrada){
                            cout<<"\nRegistro encontrado:\nID:"<<p.id<<"\nIngles actual:"<<p.ing<<"\nEspaniol actual:"<<p.esp<<"\nDescripcion actual:"<<p.desc<<"\n\n";
                            string nuevoIng,nuevoEsp,nuevaDesc;
                            cout<<"Ingrese nueva palabra en ingles: "; getline(cin,nuevoIng); if(!nuevoIng.empty()) p.ing=nuevoIng;
                            cout<<"Ingrese nueva traduccion al espaniol: "; getline(cin,nuevoEsp); if(!nuevoEsp.empty()) p.esp=nuevoEsp;
                            cout<<"Ingrese nueva descripcion: "; getline(cin,nuevaDesc); if(!nuevaDesc.empty()) p.desc=nuevaDesc;
                            guardarDiccionario(diccionario);
                            cout<<"\n? Registro actualizado.\n"; encontrado=true; break;
                        }
                    }
                    if(!encontrado) cout<<"\n??  No se encontro el registro.\n";
                    cout<<"\nDesea actualizar otra palabra? (s/n): "; cin>>repetir; cin.ignore();
                }
                break;
            }
            case 5:{ mostrarLista(diccionario); esperarMenu(); break; }
            case 6:{ traducirCodigoUsandoDiccionario(diccionario); esperarMenu(); break; }
            case 0:{ mostrarTitulo("SALIENDO DEL PROGRAMA..."); break; }
            default:{ cout<<"\nOpcion invalida.\n"; esperarMenu(); }
        }

    }while(opcion!=0);

    return 0;
}
