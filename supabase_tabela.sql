-- Rode isto no Supabase: SQL Editor > New query > Run
create table if not exists public.ranking (
    id         bigint generated always as identity primary key,
    nome       text    not null check (char_length(nome) between 1 and 30),
    tempo      integer not null check (tempo > 0 and tempo < 36000),
    nivel      smallint not null check (nivel between 1 and 4),
    criado_em  timestamptz not null default now()
);

create index if not exists ranking_nivel_tempo on public.ranking (nivel, tempo);

-- Segurança: com a chave pública, qualquer um só pode LER e ADICIONAR tempos
-- (não dá para apagar nem mudar os tempos dos outros)
alter table public.ranking enable row level security;

drop policy if exists "todos podem ver" on public.ranking;
create policy "todos podem ver" on public.ranking for select to anon using (true);

drop policy if exists "todos podem adicionar" on public.ranking;
create policy "todos podem adicionar" on public.ranking for insert to anon with check (true);

grant select, insert on public.ranking to anon;
