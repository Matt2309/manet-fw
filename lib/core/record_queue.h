// Coda unica dei record di telemetria in attesa: propri e ricevuti dai compagni, in ordine di arrivo.
// Memoria presa dall'heap una volta sola (il capogruppo non la usa e non la prende). Piena: il nuovo record sostituisce il piu' vecchio che non sia SOS; i record con SOS non si cancellano mai.
#pragma once

#include <stddef.h>
#include <stdint.h>

#include "config.h"
#include "packets.h"

class RecordQueue {
public:
    static constexpr size_t CAPACITY = TEL_QUEUE_LEN;
    static constexpr size_t MIN_CAPACITY = 16;  // sotto questo la coda non serve piu': si rinuncia

    // capacity 0: nessuna memoria (capogruppo). Se non basta l'heap si dimezza fino a MIN_CAPACITY.
    explicit RecordQueue(size_t capacity = CAPACITY) { reserve(capacity); }
    ~RecordQueue() { release(); }
    RecordQueue(const RecordQueue&) = delete;
    RecordQueue& operator=(const RecordQueue&) = delete;

    // Prende la memoria (svuota la coda) e restituisce la capacita' ottenuta; 0 se non ce n'e'.
    size_t reserve(size_t capacity);
    void release();
    size_t capacity() const { return capacity_; }

    size_t size() const { return count_; }
    bool full() const { return count_ == capacity_; }
    bool empty() const { return count_ == 0; }

    // Aggiunge un record. false se e' stato scartato (coda piena di soli SOS e record non SOS).
    bool push(const packets::TelRecord& r);

    // Copia fino a max record, dal piu' vecchio. Il numero di serie del piu' vecchio e' first_serial,
    // quello dell'ultimo copiato last_serial: servono a confermare dopo l'invio anche se nel frattempo la coda e' cambiata.
    size_t peek(packets::TelRecord* out, size_t max, uint32_t& first_serial, uint32_t& last_serial) const;

    // Numero di serie del record in posizione i (0 = il piu' vecchio).
    uint32_t serial_at(size_t i) const { return serial_[at(i)]; }

    // Toglie tutti i record con numero di serie <= serial.
    void drop_through(uint32_t serial);

    void clear();

private:
    size_t at(size_t i) const { return (head_ + i) % capacity_; }
    void pop_front();

    packets::TelRecord* rec_ = nullptr;
    uint32_t* serial_ = nullptr;
    size_t capacity_ = 0;
    size_t head_ = 0;
    size_t count_ = 0;
    uint32_t next_serial_ = 1;
};
