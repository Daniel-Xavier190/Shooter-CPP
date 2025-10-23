#include <SDL2/SDL.h>
#include <iostream>
#include <vector>
#include <cmath>
#include <cstdlib>

const int LARGURA = 640;
const int ALTURA = 480;
const float GRAVIDADE = 0.5f;
const float PULO = -10.0f;
const float ACEL = 1.0f;
const float ATRITO = 0.85f;
const float VELOCIDADE_MAX = 6.0f;

struct Projetil {
    float x, y;
    float velX, velY;
    float raio;
};

struct Inimigo {
    SDL_Rect corpo;
    bool vivo;
    float velX, velY;
    int vida;
};

struct Plataforma {
    float x, y, velX;
    int w, h;
    SDL_Rect rect() const { return {(int)x, (int)y, w, h}; }
};

std::vector<Inimigo> inimigos;
std::vector<SDL_Rect> blocos;
std::vector<Projetil> tiros;
std::vector<Plataforma> plataformas;

bool rodando = true;
bool derrotado = false;

void desenhar_grade(SDL_Renderer* renderer) {
    SDL_SetRenderDrawColor(renderer, 50, 50, 50, 100);
    for (int x = 0; x < LARGURA; x += 50)
        SDL_RenderDrawLine(renderer, x, 0, x, ALTURA);
    for (int y = 0; y < ALTURA; y += 50)
        SDL_RenderDrawLine(renderer, 0, y, LARGURA, y);
}

void carregar_inimigos() {
    if (inimigos.size() < 5) {
        Inimigo e;
        e.corpo.x = rand() % (LARGURA - 30);
        e.corpo.y = rand() % 200;
        e.corpo.w = 30;
        e.corpo.h = 30;
        e.velX = (rand() % 2 == 0) ? 1.5f : -1.5f;
        e.velY = 0;
        e.vivo = true;
        e.vida = 2;
        inimigos.push_back(e);
    }
}

void atualizar_inimigos(SDL_Rect& player) {
    for (size_t i = 0; i < inimigos.size();) {
        if (!inimigos[i].vivo) {
            inimigos.erase(inimigos.begin() + i);
            continue;
        }

        // Movimento dos inimigos em direção ao player
        float dx = player.x - inimigos[i].corpo.x;
        float dy = player.y - inimigos[i].corpo.y;
        float dist = sqrt(dx * dx + dy * dy);

        // Se o inimigo estiver perto o suficiente, ele começa a perseguir o player
        if (dist < 800.0f) { // <-- raio de detecção (pode ajustar)
            float velocidade = 1.75f; // <-- velocidade do inimigo
            if (dist > 0.0f) {
                inimigos[i].corpo.x += (int)(dx / dist * velocidade);
                inimigos[i].corpo.y += (int)(dy / dist * velocidade);
            }
        } else {
            // Caso esteja longe, ele apenas patrulha ou se move lentamente para baixo
            inimigos[i].corpo.y += (int)inimigos[i].velY;
        }

        // Remove inimigos fora da tela
        if (inimigos[i].corpo.y > ALTURA)
            inimigos.erase(inimigos.begin() + i);
        else
            ++i;
    }

    // Colisão com player
    for (auto& e : inimigos) {
        if (SDL_HasIntersection(&player, &e.corpo)) {
            derrotado = true;
        }
    }

    // Colisão com tiros
    for (size_t i = 0; i < inimigos.size();) {
        bool morto = false;
        for (size_t j = 0; j < tiros.size(); ++j) {
            SDL_Rect tiroR = {(int)tiros[j].x, (int)tiros[j].y, 8, 8};
            if (SDL_HasIntersection(&tiroR, &inimigos[i].corpo)) {
                inimigos[i].vida--;
                tiros.erase(tiros.begin() + j);
                if (inimigos[i].vida <= 0)
                    morto = true;
                break;
            }
        }
        if (morto)
            inimigos.erase(inimigos.begin() + i);
        else
            ++i;
    }
}
void atualizar_plataformas() {
    for (auto& p : plataformas) {
        p.x += p.velX;
        if (p.x < 100 || p.x + p.w > LARGURA - 100)
            p.velX *= -1;
    }
}

void checarColisao(SDL_Rect& player, float& velX, float& velY, bool& noChao, const std::vector<SDL_Rect>& blocos) {
    player.x += (int)velX;
    for (auto& bloco : blocos) {
        if (SDL_HasIntersection(&player, &bloco)) {
            if (velX > 0)
                player.x = bloco.x - player.w;
            else if (velX < 0)
                player.x = bloco.x + bloco.w;
            velX = 0;
        }
    }

    player.y += (int)velY;
    noChao = false;
    for (auto& bloco : blocos) {
        if (SDL_HasIntersection(&player, &bloco)) {
            if (velY > 0) {
                player.y = bloco.y - player.h;
                velY = 0;
                noChao = true;
            } else if (velY < 0) {
                player.y = bloco.y + bloco.h;
                velY = 0;
            }
        }
    }
}

void desenhar_plataforma(SDL_Renderer* renderer) {
    SDL_SetRenderDrawColor(renderer, 80, 150, 255, 255);
    for (auto& p : plataformas){
        SDL_Rect r = p.rect();
        SDL_RenderFillRect(renderer, &r);
        }
}

void desenhar_inimigo(SDL_Renderer* renderer) {
    SDL_SetRenderDrawColor(renderer, 255, 0, 0, 255);
    for (auto& i : inimigos)
        if (i.vivo)
            SDL_RenderFillRect(renderer, &i.corpo);
}

void atualizar_projetil() {
    for (size_t i = 0; i < tiros.size();) {
        tiros[i].x += tiros[i].velX;
        tiros[i].y += tiros[i].velY;

        SDL_Rect r = {(int)tiros[i].x, (int)tiros[i].y, (int)tiros[i].raio * 2, (int)tiros[i].raio * 2};
        bool remover = false;

        for (auto& b : blocos)
            if (SDL_HasIntersection(&r, &b))
                remover = true;

        for (auto& inimigo : inimigos)
            if (inimigo.vivo && SDL_HasIntersection(&r, &inimigo.corpo)) {
                inimigo.vivo = false;
                remover = true;
            }

        if (remover || tiros[i].x < 0 || tiros[i].x > LARGURA || tiros[i].y < 0 || tiros[i].y > ALTURA)
            tiros.erase(tiros.begin() + i);
        else
            ++i;
    }
}

void desenhar_projetil(SDL_Renderer* renderer) {
    SDL_SetRenderDrawColor(renderer, 255, 255, 0, 255);
    for (auto& t : tiros) {
        SDL_Rect r = {(int)t.x, (int)t.y, (int)t.raio * 2, (int)t.raio * 2};
        SDL_RenderFillRect(renderer, &r);
    }
}

void carregar_cenario() {
    blocos.push_back({0, ALTURA - 90, LARGURA, 50});
    blocos.push_back({200, ALTURA - 150, 100, 20});

    Plataforma p, q;
    p.x = 100;
    p.y = ALTURA - 200;
    p.w = 100;
    p.h = 20;
    p.velX = 2;
    plataformas.push_back(p);
    
    p.x = 100;
    p.y = ALTURA - 250;
    p.w = 80;
    p.h = 20;
    p.velX = 1;
    plataformas.push_back(p);
}

int main(int argc, char* argv[]) {
    SDL_Init(SDL_INIT_VIDEO);
    SDL_Window* window = SDL_CreateWindow("ShooterKnight",
                                          SDL_WINDOWPOS_CENTERED, SDL_WINDOWPOS_CENTERED,
                                          LARGURA, ALTURA, SDL_WINDOW_SHOWN);
    SDL_Renderer* renderer = SDL_CreateRenderer(window, -1, SDL_RENDERER_ACCELERATED);

    SDL_Rect player = {300, 380, 32, 32};
    float velX = 0.0f, velY = 0.0f;
    bool noChao = true;

    carregar_cenario();
    Uint32 ultimoSpawn = 0;

    while (rodando) {
        SDL_Event evento;
        while (SDL_PollEvent(&evento)) {
            if (evento.type == SDL_QUIT)
                rodando = false;

            if (evento.type == SDL_MOUSEBUTTONDOWN && evento.button.button == SDL_BUTTON_LEFT) {
                int mouseX, mouseY;
                SDL_GetMouseState(&mouseX, &mouseY);

                float dx = mouseX - (player.x + player.w / 2);
                float dy = mouseY - (player.y + player.h / 2);
                float dist = sqrt(dx * dx + dy * dy);
                if (dist == 0)
                    dist = 1;

                float velTiro = 10.0f;
                Projetil p;
                p.x = player.x + player.w / 2;
                p.y = player.y + player.h / 2;
                p.velX = velTiro * (dx / dist);
                p.velY = velTiro * (dy / dist);
                p.raio = 4;
                tiros.push_back(p);
            }
        }

        if (derrotado) {
            std::cout << "Você foi derrotado!" << std::endl;
            SDL_Delay(1000);
            rodando = false;
        }

        const Uint8* teclas = SDL_GetKeyboardState(NULL);
        if (teclas[SDL_SCANCODE_RIGHT])
            velX += ACEL;
        if (teclas[SDL_SCANCODE_LEFT])
            velX -= ACEL;

        if (velX > VELOCIDADE_MAX) velX = VELOCIDADE_MAX;
        if (velX < -VELOCIDADE_MAX) velX = -VELOCIDADE_MAX;
        velX *= ATRITO;

        if (teclas[SDL_SCANCODE_UP] && noChao) {
            velY = PULO;
            noChao = false;
        }

        velY += GRAVIDADE;
        checarColisao(player, velX, velY, noChao, blocos);
        atualizar_projetil();
        atualizar_plataformas();

        blocos.resize(2);
        for (auto& p : plataformas)
            blocos.push_back(p.rect());

        atualizar_inimigos(player);

        Uint32 tempoAtual = SDL_GetTicks();
        if (tempoAtual - ultimoSpawn > 2000) {
            carregar_inimigos();
            ultimoSpawn = tempoAtual;
        }

        SDL_SetRenderDrawColor(renderer, 0, 0, 0, 255);
        SDL_RenderClear(renderer);

        SDL_SetRenderDrawColor(renderer, 80, 80, 80, 255);
        for (auto& b : blocos) SDL_RenderFillRect(renderer, &b);

        desenhar_plataforma(renderer);
        desenhar_projetil(renderer);
        desenhar_inimigo(renderer);
        desenhar_grade(renderer);

        SDL_SetRenderDrawColor(renderer, 0, 150, 255, 255);
        SDL_RenderFillRect(renderer, &player);

        int mouseX, mouseY;
        SDL_GetMouseState(&mouseX, &mouseY);
        SDL_SetRenderDrawColor(renderer, 255, 255, 255, 100);
        SDL_RenderDrawLine(renderer, player.x + player.w / 2, player.y + player.h / 2, mouseX, mouseY);

        SDL_RenderPresent(renderer);
        SDL_Delay(16);
    }

    SDL_DestroyRenderer(renderer);
    SDL_DestroyWindow(window);
    SDL_Quit();
    return 0;
}
