#include "el_malloc.h"

el_ctl_t *el_ctl = NULL;

int el_init(){
  el_ctl =
    mmap(EL_CTL_START_ADDRESS,
         EL_PAGE_BYTES,
         PROT_READ | PROT_WRITE,
         MAP_PRIVATE | MAP_ANONYMOUS,
         -1, 0);
  assert(el_ctl == EL_CTL_START_ADDRESS);

  void *heap = 
    mmap(EL_HEAP_START_ADDRESS,
         EL_HEAP_INITIAL_SIZE,
         PROT_READ | PROT_WRITE,
         MAP_PRIVATE | MAP_ANONYMOUS,
         -1, 0);
  assert(heap == EL_HEAP_START_ADDRESS);

  el_ctl->heap_bytes = EL_HEAP_INITIAL_SIZE;
  el_ctl->heap_start = heap;
  el_ctl->heap_end   = PTR_PLUS_BYTES(heap,el_ctl->heap_bytes);

  if(el_ctl->heap_bytes < EL_BLOCK_OVERHEAD){
    fprintf(stderr,"el_init: heap size %ld to small for a block overhead %ld\n",
            el_ctl->heap_bytes,EL_BLOCK_OVERHEAD);
    return 1;
  }
 
  el_init_blocklist(&el_ctl->avail_actual);
  el_init_blocklist(&el_ctl->used_actual);
  el_ctl->avail = &el_ctl->avail_actual;
  el_ctl->used  = &el_ctl->used_actual;

  size_t size = el_ctl->heap_bytes - EL_BLOCK_OVERHEAD;
  el_blockhead_t *ablock = el_ctl->heap_start;
  ablock->size = size;
  ablock->state = EL_AVAILABLE;
  el_blockfoot_t *afoot = el_get_footer(ablock);
  afoot->size = size;

  ablock->prev = el_ctl->avail->beg;
  ablock->next = el_ctl->avail->beg->next;
  ablock->prev->next = ablock;
  ablock->next->prev = ablock;
  el_ctl->avail->length++;
  el_ctl->avail->bytes += (ablock->size + EL_BLOCK_OVERHEAD);

  return 0;
}

void el_cleanup(){
  munmap(el_ctl->heap_start, el_ctl->heap_bytes);
  munmap(el_ctl, EL_PAGE_BYTES);
}

el_blockfoot_t *el_get_footer(el_blockhead_t *head){
  size_t size = head->size;
  el_blockfoot_t *foot = PTR_PLUS_BYTES(head, sizeof(el_blockhead_t) + size);
  return foot;
}

el_blockhead_t *el_get_header(el_blockfoot_t *foot){
  size_t size = foot->size;
  el_blockhead_t *head = PTR_MINUS_BYTES(foot, sizeof(el_blockhead_t) + size);
  return head;
}

el_blockhead_t *el_block_above(el_blockhead_t *block){
  el_blockhead_t *higher =
    PTR_PLUS_BYTES(block, block->size + EL_BLOCK_OVERHEAD);
  if((void *) higher >= (void*) el_ctl->heap_end){
    return NULL;
  }
  else{
    return higher;
  }
}

el_blockhead_t *el_block_below(el_blockhead_t *block){
  
  el_blockfoot_t *temp=PTR_MINUS_BYTES(block, sizeof(el_blockfoot_t));
  if((void *) temp < (void*) el_ctl->heap_start){
    return NULL;
  }
  el_blockhead_t *lower =PTR_MINUS_BYTES(block,temp->size+EL_BLOCK_OVERHEAD);

  if((void *) lower < (void*) el_ctl->heap_start){
    return NULL;
  }
  else{
    return lower;
  }
}

void el_print_blocklist(el_blocklist_t *list){
  printf("{length: %3lu  bytes: %5lu}\n", list->length,list->bytes);
  el_blockhead_t *block = list->beg;
  for(int i=0; i<list->length; i++){
    printf("  ");
    block = block->next;
    printf("[%3d] head @ %p ", i, block);
    printf("{state: %c  size: %5lu}\n", block->state,block->size);
  }
}

void el_print_block(el_blockhead_t *block){
  el_blockfoot_t *foot = el_get_footer(block);
  printf("%p\n", block);
  printf("  state:      %c\n", block->state);
  printf("  size:       %lu (total: 0x%lx)\n", block->size, block->size+EL_BLOCK_OVERHEAD);
  printf("  prev:       %p\n", block->prev);
  printf("  next:       %p\n", block->next);
  printf("  user:       %p\n", PTR_PLUS_BYTES(block,sizeof(el_blockhead_t)));
  printf("  foot:       %p\n", foot);
  printf("  foot->size: %lu\n", foot->size);
}

void el_print_heap_blocks(){
  int i = 0;
  el_blockhead_t *cur = el_ctl->heap_start;
  while(cur != NULL){
    printf("[%3d] @ ",i);
    el_print_block(cur);
    cur = el_block_above(cur);
    i++;
  }
}  

void el_print_stats(){
  printf("HEAP STATS (overhead per node: %lu)\n",EL_BLOCK_OVERHEAD);
  printf("heap_start:  %p\n",el_ctl->heap_start); 
  printf("heap_end:    %p\n",el_ctl->heap_end); 
  printf("total_bytes: %lu\n",el_ctl->heap_bytes);
  printf("AVAILABLE LIST: ");
  el_print_blocklist(el_ctl->avail);
  printf("USED LIST: ");
  el_print_blocklist(el_ctl->used);
  printf("HEAP BLOCKS:\n");
  el_print_heap_blocks();
}

void el_init_blocklist(el_blocklist_t *list){
  list->beg        = &(list->beg_actual); 
  list->beg->state = EL_BEGIN_BLOCK;
  list->beg->size  = EL_UNINITIALIZED;
  list->end        = &(list->end_actual); 
  list->end->state = EL_END_BLOCK;
  list->end->size  = EL_UNINITIALIZED;
  list->beg->next  = list->end;
  list->beg->prev  = NULL;
  list->end->next  = NULL;
  list->end->prev  = list->beg;
  list->length     = 0;
  list->bytes      = 0;
}  

void el_add_block_front(el_blocklist_t *list, el_blockhead_t *block){
  el_blockhead_t *first=list->beg->next;
  
  list->beg->next=block;
  block->next=first;
  first->prev=block;
  block->prev=list->beg;

  list->length++;
  list->bytes+=block->size+EL_BLOCK_OVERHEAD;
  return;
}

void el_remove_block(el_blocklist_t *list, el_blockhead_t *block){

  el_blockhead_t *temp=list->beg->next;

  for(int i=0;i<list->length;i++){

    if(temp==block){
      block->next->prev=block->prev;
      block->prev->next=block->next;
      
      list->length--;
      list->bytes-=block->size+EL_BLOCK_OVERHEAD;
      return;
    }
    temp=temp->next;
  }
}

el_blockhead_t *el_find_first_avail(size_t size){
  el_blockhead_t *temp=el_ctl->avail_actual.beg;

  for(int i=0;i<el_ctl->avail_actual.length;i++){
    temp=temp->next;
    if(temp->size>=size){
      return temp;
    }
    
  }
  return NULL;
}

el_blockhead_t *el_split_block(el_blockhead_t *block, size_t new_size){

  if(block->size<=new_size+EL_BLOCK_OVERHEAD){
    return NULL;
  }

  el_blockhead_t *temp =PTR_PLUS_BYTES(block, new_size + EL_BLOCK_OVERHEAD);
  temp->size=block->size-new_size-EL_BLOCK_OVERHEAD;
  block->size=new_size;
  el_get_footer(temp)->size=temp->size;
  el_get_footer(block)->size=new_size;
  
  return temp;
}

void *el_malloc(size_t nbytes){
  el_blockhead_t *blockB=el_find_first_avail(nbytes);
  if(blockB==NULL){
    return NULL;
  }
  el_remove_block(el_ctl->avail,blockB);

  if(blockB->size!=nbytes){
    el_blockhead_t *blockA=el_split_block(blockB,nbytes);
    if(blockA==NULL){
    el_add_block_front(el_ctl->used,blockB);
    return NULL;
    }
    blockA->state=EL_AVAILABLE;
    el_add_block_front(el_ctl->avail,blockA);
  }
  blockB->state=EL_USED;
  el_add_block_front(el_ctl->used,blockB);
  return PTR_PLUS_BYTES(blockB,sizeof(el_blockhead_t));
}

void el_merge_block_with_above(el_blockhead_t *lower){
  el_blockhead_t *higher=el_block_above(lower);

  if(higher==NULL||higher->state!=EL_AVAILABLE){
    return;
  }

  el_remove_block(el_ctl->avail,lower);
  el_remove_block(el_ctl->avail,higher);

  lower->size+=higher->size+EL_BLOCK_OVERHEAD;
  el_get_footer(lower)->size=lower->size;
  el_add_block_front(el_ctl->avail,lower);
}

void el_free(void *ptr){

  el_blockhead_t *block = PTR_MINUS_BYTES(ptr,sizeof(el_blockhead_t));
  block->state=EL_AVAILABLE;

  el_remove_block(el_ctl->used,block);
  el_add_block_front(el_ctl->avail,block);
  
  el_merge_block_with_above(block);
  block=el_block_below(block);
  if(block!=NULL&&block->state==EL_AVAILABLE){
    el_merge_block_with_above(block);
  }

  return;
}

int el_append_pages_to_heap(int npages){

  int size = EL_PAGE_BYTES * npages;
  void *temp =mmap(el_ctl->heap_end,size,PROT_READ | PROT_WRITE,MAP_PRIVATE | MAP_ANONYMOUS,-1, 0);

  if (temp == MAP_FAILED||temp != el_ctl->heap_end) {
    printf("ERROR: Unable to mmap() additional %i pages\n",npages);
    return 1;
  }
  
  el_ctl->heap_bytes += size;
  el_ctl->heap_end = PTR_PLUS_BYTES(el_ctl->heap_end, size);

  el_blockhead_t *block = (el_blockhead_t *)temp;

  block->size = size - EL_BLOCK_OVERHEAD;
  block->state = EL_AVAILABLE;
  el_get_footer(block)->size = block->size;

  el_add_block_front(el_ctl->avail, block);

  el_merge_block_with_above(block);
  block=el_block_below(block);
  if(block!=NULL&&block->state==EL_AVAILABLE){
    el_merge_block_with_above(block);
  }

  return 0;
}
